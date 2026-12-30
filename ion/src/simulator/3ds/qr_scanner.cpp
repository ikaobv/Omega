#include <ion/qr_scanner.h>
#include <ion/src/external/quirc/quirc.h>
#include <3ds.h>
#include <algorithm>
#include <stdlib.h>
#include <string.h>

/* The main thread shows the pictures, and another one looks for codes in some
 * of them, because it takes longer than a frame. */

namespace Ion {
namespace QRScanner {

// The largest pictures: the cameras don't focus, so small codes need them
static constexpr int k_width = 640;
static constexpr int k_height = 480;
static constexpr u32 k_pictureSize = k_width * k_height * sizeof(u16);
static constexpr u32 k_camera = SELECT_OUT1;
static constexpr u32 k_port = PORT_CAM1;
static constexpr size_t k_stackSize = 64 * 1024;

static bool sIsOpen = false; // Between start and stop
static bool sIsCapturing = false;
static u16 * sPicture = nullptr;
static u32 sTransferSize = 0;
static Handle sReceiveEvent = 0;
static Handle sErrorEvent = 0;
static u64 sReceiveTime = 0;
static aptHookCookie sHook;

static Thread sThread = nullptr;
static struct quirc * sDecoder = nullptr;
static LightEvent sPictureEvent;
static volatile bool sThreadShouldStop = false;
static volatile bool sDecoderIsBusy = false;
static LightLock sCodeLock;
// The codes of the last picture that had any
static constexpr int k_maxNumberOfCodes = 8;
static constexpr size_t k_maxCodeSize = 2953; // For bytes
static char sCodes[k_maxNumberOfCodes][k_maxCodeSize];
static size_t sCodeLengths[k_maxNumberOfCodes];
static int sNumberOfCodes = 0;

static void decode() {
  // They are too large for the stack
  static struct quirc_code code;
  static struct quirc_data data;
  quirc_end(sDecoder);
  int count = quirc_count(sDecoder);
  bool isFirst = true;
  for (int i = 0; i < count; i++) {
    quirc_extract(sDecoder, i, &code);
    quirc_decode_error_t error = quirc_decode(&code, &data);
    if (error == QUIRC_ERROR_DATA_ECC) {
      quirc_flip(&code);
      error = quirc_decode(&code, &data);
    }
    if (error != QUIRC_SUCCESS || data.payload_len <= 0 || data.payload_len > static_cast<int>(k_maxCodeSize)) {
      continue;
    }
    LightLock_Lock(&sCodeLock);
    if (isFirst) {
      sNumberOfCodes = 0;
      isFirst = false;
    }
    if (sNumberOfCodes < k_maxNumberOfCodes) {
      memcpy(sCodes[sNumberOfCodes], data.payload, data.payload_len);
      sCodeLengths[sNumberOfCodes++] = data.payload_len;
    }
    LightLock_Unlock(&sCodeLock);
  }
}

static void threadMain(void *) {
  while (true) {
    LightEvent_Wait(&sPictureEvent);
    if (sThreadShouldStop) {
      return;
    }
    decode();
    __dmb();
    sDecoderIsBusy = false;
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
  sReceiveTime = osGetTime();
  return R_SUCCEEDED(CAMU_SetReceiving(&sReceiveEvent, sPicture, k_port, k_pictureSize, static_cast<s16>(sTransferSize)));
}

static void stopCapture() {
  if (!sIsCapturing) {
    return;
  }
  sIsCapturing = false;
  CAMU_StopCapture(k_port);
  // The memory must not be written to anymore
  bool isBusy = true;
  for (int i = 0; i < 50 && R_SUCCEEDED(CAMU_IsBusy(&isBusy, k_port)) && isBusy; i++) {
    svcSleepThread(2000000);
  }
  CAMU_ClearBuffer(k_port);
  closeHandle(&sReceiveEvent);
  closeHandle(&sErrorEvent);
  CAMU_Activate(SELECT_NONE);
}

static bool startCapture() {
  sIsCapturing = true;
  bool success = R_SUCCEEDED(CAMU_SetSize(k_camera, SIZE_VGA, CONTEXT_A))
    && R_SUCCEEDED(CAMU_SetOutputFormat(k_camera, OUTPUT_RGB_565, CONTEXT_A))
    && R_SUCCEEDED(CAMU_SetFrameRate(k_camera, FRAME_RATE_15));
  // The reading may work without these
  CAMU_SetNoiseFilter(k_camera, true);
  CAMU_SetAutoExposure(k_camera, true);
  CAMU_SetAutoWhiteBalance(k_camera, true);
  CAMU_SetTrimming(k_port, false);
  success = success
    && R_SUCCEEDED(CAMU_GetMaxBytes(&sTransferSize, k_width, k_height))
    && R_SUCCEEDED(CAMU_SetTransferBytes(k_port, sTransferSize, k_width, k_height))
    && R_SUCCEEDED(CAMU_Activate(k_camera))
    && R_SUCCEEDED(CAMU_GetBufferErrorInterruptEvent(&sErrorEvent, k_port))
    && R_SUCCEEDED(CAMU_ClearBuffer(k_port))
    && receive()
    && R_SUCCEEDED(CAMU_StartCapture(k_port));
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
  if (R_FAILED(camInit())) {
    return false;
  }
  sIsOpen = true;
  aptHook(&sHook, aptHookCallback, nullptr);
  sThreadShouldStop = false;
  sDecoderIsBusy = false;
  sNumberOfCodes = 0;
  LightLock_Init(&sCodeLock);
  LightEvent_Init(&sPictureEvent, RESET_ONESHOT);
  sPicture = static_cast<u16 *>(malloc(k_pictureSize));
  sDecoder = quirc_new();
  if (sPicture == nullptr || sDecoder == nullptr || quirc_resize(sDecoder, k_width, k_height) != 0) {
    stop();
    return false;
  }
  /* New 3DS models have another core for applications. Otherwise, use the time
   * that the main thread leaves. */
  s32 priority = 0x30;
  svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
  bool isNew3DS = false;
  APT_CheckNew3DS(&isNew3DS);
  if (isNew3DS) {
    sThread = threadCreate(threadMain, nullptr, k_stackSize, priority, 2, false);
  }
  if (sThread == nullptr) {
    sThread = threadCreate(threadMain, nullptr, k_stackSize, std::min<s32>(priority + 1, 0x3F), -2, false);
  }
  if (sThread == nullptr || !startCapture()) {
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
  if (sThread != nullptr) {
    sThreadShouldStop = true;
    LightEvent_Signal(&sPictureEvent);
    threadJoin(sThread, U64_MAX);
    threadFree(sThread);
    sThread = nullptr;
  }
  if (sDecoder != nullptr) {
    quirc_destroy(sDecoder);
    sDecoder = nullptr;
  }
  free(sPicture);
  sPicture = nullptr;
  aptUnhook(&sHook);
  camExit();
  sIsOpen = false;
}

bool getPicture(KDColor * pixels, int width, int height) {
  constexpr u64 k_timeout = 1000; // Milliseconds
  if (!sIsOpen) {
    return false;
  }
  if (!sIsCapturing) {
    // After the HOME menu, or an error
    if (osGetTime() - sReceiveTime >= k_timeout) {
      sReceiveTime = osGetTime();
      startCapture();
    }
    return false;
  }
  if (svcWaitSynchronization(sErrorEvent, 0) == 0) {
    // A part of the picture was lost: the console was too busy
    closeHandle(&sReceiveEvent);
    if (!receive() || R_FAILED(CAMU_StartCapture(k_port))) {
      stopCapture();
    }
    return false;
  }
  if (svcWaitSynchronization(sReceiveEvent, 0) != 0) {
    if (osGetTime() - sReceiveTime >= k_timeout) {
      stopCapture();
    }
    return false;
  }
  for (int y = 0; y < height; y++) {
    const u16 * line = sPicture + (y * k_height / height) * k_width;
    for (int x = 0; x < width; x++) {
      *pixels++ = KDColor::RGB16(line[x * k_width / width]);
    }
  }
  if (!sDecoderIsBusy) {
    uint8_t * destination = quirc_begin(sDecoder, nullptr, nullptr);
    for (int i = 0; i < k_width * k_height; i++) {
      // Green is the most precise component, and most of the luminance
      destination[i] = (sPicture[i] >> 3) & 0xFC;
    }
    sDecoderIsBusy = true;
    __dmb();
    LightEvent_Signal(&sPictureEvent);
  }
  if (!receive()) {
    stopCapture();
  }
  return true;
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
