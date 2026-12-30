#include <ion/qr_scanner.h>
#include "qr_decoder.h"
#include <3ds.h>
#include <algorithm>
#include <stdlib.h>
#include <string.h>

/* The main thread shows the pictures. Another one receives them, because the
 * camera doesn't wait: if the next picture isn't asked for at once, a part of it
 * is lost. A third one looks for codes, which takes longer than a frame. */

namespace Ion {
namespace QRScanner {

// The largest pictures: the cameras don't focus, so small codes need them
static constexpr int k_width = Decoder::k_width;
static constexpr int k_height = Decoder::k_height;
static constexpr u32 k_pictureSize = k_width * k_height * sizeof(u16);
static constexpr u32 k_camera = SELECT_OUT1;
static constexpr u32 k_port = PORT_CAM1;
static constexpr u64 k_timeout = 1000; // Milliseconds

static bool sIsOpen = false; // Between start and stop
static bool sIsCapturing = false;
static u32 sTransferSize = 0;
static Handle sReceiveEvent = 0;
static Handle sErrorEvent = 0;
static Handle sStopEvent = 0;
static u64 sStartTime = 0;
static aptHookCookie sHook;

/* One picture per thread, and the last complete one. They are never freed: the
 * camera service writes there on its own. */
static constexpr int k_numberOfPictures = 4;
static u16 * sPictures[k_numberOfPictures];
static LightLock sPictureLock; // For these indexes
static int sReceivedPicture = 0;
static int sLastPicture = -1;
static int sShownPicture = -1;
static int sDecodedPicture = -1;
static bool sLastPictureIsNew = false;

static constexpr size_t k_captureStackSize = 16 * 1024;
static constexpr size_t k_decoderStackSize = 128 * 1024;
static Thread sCaptureThread = nullptr;
static volatile bool sCaptureHasFailed = false;
static Thread sDecoderThread = nullptr;
static Decoder sDecoder;
static LightEvent sPictureEvent;
static volatile bool sDecoderShouldStop = false;
static volatile bool sHasSeenCode = false;

static LightLock sCodeLock;
// The codes of the last picture that had any
static constexpr int k_maxNumberOfCodes = 8;
static char sCodes[k_maxNumberOfCodes][Decoder::k_maxCodeSize];
static size_t sCodeLengths[k_maxNumberOfCodes];
static int sNumberOfCodes = 0;

static void pushCode(const uint8_t * data, size_t length, void * context) {
  bool * isFirst = static_cast<bool *>(context);
  LightLock_Lock(&sCodeLock);
  if (*isFirst) {
    sNumberOfCodes = 0;
    *isFirst = false;
  }
  if (sNumberOfCodes < k_maxNumberOfCodes) {
    memcpy(sCodes[sNumberOfCodes], data, length);
    sCodeLengths[sNumberOfCodes++] = length;
  }
  LightLock_Unlock(&sCodeLock);
}

static void decoderMain(void *) {
  int preparation = 0;
  int picturesSinceCode = Decoder::k_numberOfPreparations;
  while (true) {
    LightEvent_Wait(&sPictureEvent);
    if (sDecoderShouldStop) {
      return;
    }
    LightLock_Lock(&sPictureLock);
    sDecodedPicture = sLastPicture;
    LightLock_Unlock(&sPictureLock);
    if (sDecodedPicture < 0) {
      continue;
    }
    bool isFirst = true;
    bool hasSeenCode = false;
    int numberOfCodes = sDecoder.decode(sPictures[sDecodedPicture], static_cast<Decoder::Preparation>(preparation), &hasSeenCode, pushCode, &isFirst);
    LightLock_Lock(&sPictureLock);
    sDecodedPicture = -1;
    LightLock_Unlock(&sPictureLock);
    // Keep a preparation that works, for the following parts
    if (numberOfCodes == 0) {
      preparation = (preparation + 1) % Decoder::k_numberOfPreparations;
    }
    picturesSinceCode = hasSeenCode ? 0 : picturesSinceCode + 1;
    sHasSeenCode = picturesSinceCode < Decoder::k_numberOfPreparations;
  }
}

static void closeHandle(Handle * handle) {
  if (*handle != 0) {
    svcCloseHandle(*handle);
    *handle = 0;
  }
}

static bool receive() {
  closeHandle(&sReceiveEvent);
  return R_SUCCEEDED(CAMU_SetReceiving(&sReceiveEvent, sPictures[sReceivedPicture], k_port, k_pictureSize, static_cast<s16>(sTransferSize)));
}

static void didReceivePicture() {
  LightLock_Lock(&sPictureLock);
  sLastPicture = sReceivedPicture;
  sLastPictureIsNew = true;
  for (int i = 0; i < k_numberOfPictures; i++) {
    if (i != sLastPicture && i != sShownPicture && i != sDecodedPicture) {
      sReceivedPicture = i;
      break;
    }
  }
  LightLock_Unlock(&sPictureLock);
}

static void captureMain(void *) {
  while (true) {
    Handle events[] = {sStopEvent, sErrorEvent, sReceiveEvent};
    s32 index = -1;
    if (svcWaitSynchronizationN(&index, events, 3, false, k_timeout * 1000000) != 0) {
      break; // Too long without a picture, or an error
    }
    if (index == 0) {
      return;
    }
    if (index == 1) {
      // A part of the picture was lost: forget it and start again
      closeHandle(&sReceiveEvent);
      CAMU_ClearBuffer(k_port);
      if (!receive() || R_FAILED(CAMU_StartCapture(k_port))) {
        break;
      }
      continue;
    }
    didReceivePicture();
    if (!receive()) {
      break;
    }
    LightEvent_Signal(&sPictureEvent);
  }
  sCaptureHasFailed = true;
}

static void joinThread(Thread * thread) {
  if (*thread != nullptr) {
    threadJoin(*thread, U64_MAX);
    threadFree(*thread);
    *thread = nullptr;
  }
}

static void stopCapture() {
  if (!sIsCapturing) {
    return;
  }
  sIsCapturing = false;
  if (sCaptureThread != nullptr) {
    svcSignalEvent(sStopEvent);
    joinThread(&sCaptureThread);
  }
  CAMU_StopCapture(k_port);
  bool isBusy = true;
  for (int i = 0; i < 50 && R_SUCCEEDED(CAMU_IsBusy(&isBusy, k_port)) && isBusy; i++) {
    svcSleepThread(2000000);
  }
  CAMU_ClearBuffer(k_port);
  closeHandle(&sReceiveEvent);
  closeHandle(&sErrorEvent);
  closeHandle(&sStopEvent);
  CAMU_Activate(SELECT_NONE);
}

static s32 mainPriority() {
  s32 priority = 0x30;
  svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
  return priority;
}

static bool startCapture() {
  sIsCapturing = true;
  sCaptureHasFailed = false;
  sStartTime = osGetTime();
  bool success = R_SUCCEEDED(CAMU_SetSize(k_camera, SIZE_VGA, CONTEXT_A))
    && R_SUCCEEDED(CAMU_SetOutputFormat(k_camera, OUTPUT_RGB_565, CONTEXT_A))
    && R_SUCCEEDED(CAMU_SetFrameRate(k_camera, FRAME_RATE_15));
  // The reading may work without these
  CAMU_SetNoiseFilter(k_camera, true);
  CAMU_SetAutoExposure(k_camera, true);
  CAMU_SetAutoWhiteBalance(k_camera, true);
  CAMU_SetTrimming(k_port, false);
  success = success
    && R_SUCCEEDED(svcCreateEvent(&sStopEvent, RESET_ONESHOT))
    && R_SUCCEEDED(CAMU_GetMaxBytes(&sTransferSize, k_width, k_height))
    && R_SUCCEEDED(CAMU_SetTransferBytes(k_port, sTransferSize, k_width, k_height))
    && R_SUCCEEDED(CAMU_Activate(k_camera))
    && R_SUCCEEDED(CAMU_GetBufferErrorInterruptEvent(&sErrorEvent, k_port))
    && R_SUCCEEDED(CAMU_ClearBuffer(k_port))
    && receive()
    && R_SUCCEEDED(CAMU_StartCapture(k_port));
  if (success) {
    // It hardly works, but when it has to it can't wait for the main thread
    sCaptureThread = threadCreate(captureMain, nullptr, k_captureStackSize, std::max<s32>(mainPriority() - 1, 0x19), -2, false);
    success = sCaptureThread != nullptr;
  }
  if (!success) {
    stopCapture();
  }
  return success;
}

static void aptHookCallback(APT_HookType hook, void *) {
  // The HOME menu and the sleep mode need the camera to be off
  if (hook == APTHOOK_ONSUSPEND || hook == APTHOOK_ONSLEEP) {
    stopCapture();
  }
}

bool start() {
  if (sIsOpen) {
    return true;
  }
  for (int i = 0; i < k_numberOfPictures; i++) {
    if (sPictures[i] == nullptr) {
      sPictures[i] = static_cast<u16 *>(malloc(k_pictureSize));
    }
    if (sPictures[i] == nullptr) {
      return false;
    }
  }
  if (R_FAILED(camInit())) {
    return false;
  }
  sIsOpen = true;
  aptHook(&sHook, aptHookCallback, nullptr);
  sDecoderShouldStop = false;
  sHasSeenCode = false;
  sNumberOfCodes = 0;
  sReceivedPicture = 0;
  sLastPicture = sShownPicture = sDecodedPicture = -1;
  sLastPictureIsNew = false;
  LightLock_Init(&sPictureLock);
  LightLock_Init(&sCodeLock);
  LightEvent_Init(&sPictureEvent, RESET_ONESHOT);
  if (!sDecoder.init()) {
    stop();
    return false;
  }
  /* New 3DS models have another core for applications. Otherwise, use the time
   * that the main thread leaves. */
  s32 priority = mainPriority();
  bool isNew3DS = false;
  APT_CheckNew3DS(&isNew3DS);
  if (isNew3DS) {
    sDecoderThread = threadCreate(decoderMain, nullptr, k_decoderStackSize, priority, 2, false);
  }
  if (sDecoderThread == nullptr) {
    sDecoderThread = threadCreate(decoderMain, nullptr, k_decoderStackSize, std::min<s32>(priority + 1, 0x3F), -2, false);
  }
  if (sDecoderThread == nullptr || !startCapture()) {
    stop();
    return false;
  }
  return true;
}

void stop() {
  if (!sIsOpen) {
    return;
  }
  stopCapture();
  if (sDecoderThread != nullptr) {
    sDecoderShouldStop = true;
    LightEvent_Signal(&sPictureEvent);
    joinThread(&sDecoderThread);
  }
  sDecoder.deinit();
  aptUnhook(&sHook);
  camExit();
  sIsOpen = false;
}

bool getPicture(KDColor * pixels, int width, int height) {
  if (!sIsOpen) {
    return false;
  }
  if (sCaptureHasFailed) {
    stopCapture();
  }
  if (!sIsCapturing) {
    // After the HOME menu, or an error
    if (osGetTime() - sStartTime >= k_timeout) {
      startCapture();
    }
    return false;
  }
  LightLock_Lock(&sPictureLock);
  bool isNew = sLastPictureIsNew;
  sLastPictureIsNew = false;
  if (isNew) {
    sShownPicture = sLastPicture;
  }
  LightLock_Unlock(&sPictureLock);
  if (!isNew) {
    return false;
  }
  const u16 * picture = sPictures[sShownPicture];
  for (int y = 0; y < height; y++) {
    const u16 * line = picture + (y * k_height / height) * k_width;
    for (int x = 0; x < width; x++) {
      *pixels++ = KDColor::RGB16(line[x * k_width / width]);
    }
  }
  LightLock_Lock(&sPictureLock);
  sShownPicture = -1;
  LightLock_Unlock(&sPictureLock);
  return true;
}

bool hasSeenCode() {
  return sHasSeenCode;
}

size_t popCode(char * buffer, size_t bufferSize) {
  LightLock_Lock(&sCodeLock);
  size_t length = 0;
  if (sNumberOfCodes > 0) {
    sNumberOfCodes--;
    length = std::min(sCodeLengths[sNumberOfCodes], bufferSize);
    memcpy(buffer, sCodes[sNumberOfCodes], length);
  }
  LightLock_Unlock(&sCodeLock);
  return length;
}

}
}
