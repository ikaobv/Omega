#include "import_controller.h"
#include <apps/apps_container.h>
#include <apps/code/script_store.h>
#include <ion/qr_scanner.h>
#include <ion/stereo.h>
#include <poincare/expression.h>
#include <poincare/preferences.h>
#include <poincare/print_float.h>
#include <poincare/serialization_helper.h>
#include <algorithm>
#include <assert.h>
#include <string.h>

using namespace Poincare;

namespace QR {

#ifdef _3DS
#define QR_INSERT_KEY "A"
#define QR_SCRIPT_KEY "X"
#define QR_SCAN_KEY "Y"
#define QR_CLOSE_KEY "B"
#else
#define QR_INSERT_KEY "OK"
#define QR_SCRIPT_KEY "alpha"
#define QR_SCAN_KEY "shift"
#define QR_CLOSE_KEY "back"
#endif

constexpr int ImportController::ContentView::k_pictureWidth;
constexpr int ImportController::ContentView::k_pictureHeight;
constexpr KDCoordinate ImportController::ContentView::k_margin;
constexpr const KDFont * ImportController::ContentView::k_font;

static KDColor sPicture[288 * 216];

bool HandleEventOnImportLeaf(Ion::Events::Event event, const MessageTree * node, InputEventHandler * sender, LatexTarget target, ScriptDelegate * delegate) {
  if (node->label() != I18n::Message::QRImport || (event != Ion::Events::OK && event != Ion::Events::EXE)) {
    return false;
  }
  Container::activeApp()->dismissModalViewController();
  OpenImportController(sender, target, delegate);
  return true;
}

static void openImportController(InputEventHandler * sender, LatexTarget target, ScriptDelegate * delegate, DataDelegate * dataDelegate) {
  App * app = Container::activeApp();
  if (GlobalPreferences::sharedGlobalPreferences()->isInExamMode()) {
    app->displayWarning(I18n::Message::ForbidenAppInExamMode1, I18n::Message::ForbidenAppInExamMode2);
    return;
  }
  ImportController * controller = AppsContainer::sharedAppsContainer()->qrImportController();
  controller->configure(sender, target, delegate, dataDelegate);
  app->displayModalViewController(controller, 0.0f, 0.0f);
}

void OpenImportController(InputEventHandler * sender, LatexTarget target, ScriptDelegate * delegate) {
  openImportController(sender, target, delegate, nullptr);
}

void OpenDataImportController(DataDelegate * delegate) {
  openImportController(nullptr, LatexTarget::Calculator, nullptr, delegate);
}

/* View */

void ImportController::ContentView::reload() {
  layoutSubviews();
  markRectAsDirty(bounds());
}

void ImportController::ContentView::layoutSubviews(bool force) {
  bool showsFormula = m_controller->m_state == State::Result && !m_expressionView.layout().isUninitialized();
  KDCoordinate y = k_titleHeight + k_numberOfSourceRows * k_font->glyphSize().height();
  KDCoordinate height = bounds().height() - y - k_footerHeight;
  m_expressionView.setFrame(showsFormula ? KDRect(k_margin, y, bounds().width() - 2 * k_margin, height) : KDRectZero, force);
}

int ImportController::ContentView::numberOfTextRows() const {
  return (bounds().height() - k_titleHeight - k_footerHeight) / k_font->glyphSize().height();
}

void ImportController::ContentView::drawRect(KDContext * ctx, KDRect rect) const {
  if (m_controller->m_state == State::Scanning) {
    drawScanner(ctx);
  } else if (m_controller->m_state != State::Closed) {
    drawResult(ctx);
  }
}

KDCoordinate ImportController::ContentView::drawWrappedText(KDContext * ctx, const char * text, KDRect rect, KDColor color, bool wrapWords) const {
  KDSize glyph = k_font->glyphSize();
  int numberOfColumns = rect.width() / glyph.width();
  KDCoordinate y = rect.y();
  UTF8Decoder decoder(text);
  const char * line = text;
  while (*line != 0 && y + glyph.height() <= rect.bottom() + 1) {
    // Find the end of the line
    const char * end = line;
    const char * lastSpace = nullptr;
    int column = 0;
    while (*end != 0 && *end != '\n' && column < numberOfColumns) {
      if (*end == ' ') {
        lastSpace = end;
      }
      do {
        end++;
      } while ((*end & 0xC0) == 0x80);
      column++;
    }
    if (wrapWords && *end != 0 && *end != ' ' && *end != '\n' && lastSpace != nullptr) {
      end = lastSpace;
    }
    ctx->drawString(line, KDPoint(rect.x(), y), k_font, color, Palette::BackgroundHard, end - line);
    y += glyph.height();
    line = *end == '\n' || (wrapWords && *end == ' ') ? end + 1 : end;
  }
  return y;
}

void ImportController::ContentView::drawScanner(KDContext * ctx) const {
  KDRect picture = pictureFrame();
  KDCoordinate x = picture.right() + 1 + 2 * k_margin;
  // Around the picture, not under it, to avoid blinking
  ctx->fillRect(KDRect(0, 0, bounds().width(), k_margin), Palette::BackgroundHard);
  ctx->fillRect(KDRect(0, picture.bottom() + 1, bounds().width(), bounds().height() - picture.bottom() - 1), Palette::BackgroundHard);
  ctx->fillRect(KDRect(0, k_margin, k_margin, k_pictureHeight), Palette::BackgroundHard);
  ctx->fillRect(KDRect(picture.right() + 1, k_margin, bounds().width() - picture.right() - 1, k_pictureHeight), Palette::BackgroundHard);
  ctx->fillRectWithPixels(picture, sPicture, nullptr);

  KDCoordinate width = bounds().width() - x;
  KDCoordinate lineHeight = k_font->glyphSize().height();
  KDCoordinate y = drawWrappedText(ctx, I18n::translate(I18n::Message::QRAim), KDRect(x, k_margin, width, 6 * lineHeight), Palette::PrimaryText, true);
  if (m_controller->m_message != I18n::Message::Default) {
    y = drawWrappedText(ctx, I18n::translate(m_controller->m_message), KDRect(x, y + lineHeight / 2, width, 4 * lineHeight), Palette::AccentText, true);
  }
  const Payload & payload = m_controller->m_payload;
  if (payload.numberOfParts() > 1) {
    // One square per part
    y += lineHeight / 2;
    ctx->drawString(I18n::translate(I18n::Message::QRParts), KDPoint(x, y), k_font, Palette::PrimaryText, Palette::BackgroundHard);
    y += lineHeight + 2;
    KDCoordinate bottom = bounds().height() - lineHeight - k_margin;
    KDCoordinate size = 14;
    while (size > 3 && ((payload.numberOfParts() + width / size - 1) / (width / size)) * size > bottom - y) {
      size--;
    }
    int columns = width / size;
    for (int i = 0; i < payload.numberOfParts(); i++) {
      KDRect square(x + (i % columns) * size, y + (i / columns) * size, size - 1, size - 1);
      ctx->fillRect(square, payload.isPartRead(i) ? Palette::AccentText : Palette::ListCellBorder);
    }
  }
  ctx->drawString(QR_CLOSE_KEY, KDPoint(x, bounds().height() - lineHeight - 1), k_font, Palette::PrimaryText, Palette::BackgroundHard);
  ctx->drawString(I18n::translate(I18n::Message::QRClose), KDPoint(x + (strlen(QR_CLOSE_KEY) + 1) * k_font->glyphSize().width(), bounds().height() - lineHeight - 1), k_font, Palette::SecondaryText, Palette::BackgroundHard);
}

void ImportController::ContentView::drawFooter(KDContext * ctx) const {
  KDCoordinate y = bounds().height() - k_footerHeight;
  ctx->fillRect(KDRect(0, y, bounds().width(), 1), Palette::ListCellBorder);
  struct Action {
    const char * key;
    I18n::Message name;
    bool isAvailable;
  };
  bool canInsert = m_controller->canInsert();
  bool canCreateScript = m_controller->canCreateScript();
  const Action actions[] = {
    {QR_INSERT_KEY, I18n::Message::QRInsert, canInsert},
    // The main key always does something
    {canInsert ? QR_SCRIPT_KEY : QR_INSERT_KEY, I18n::Message::QRNewScript, canCreateScript},
    {QR_SCAN_KEY, I18n::Message::QRScanAgain, true},
    {QR_CLOSE_KEY, I18n::Message::QRClose, true},
  };
  KDPoint p(k_margin, y + 9);
  KDCoordinate space = k_font->glyphSize().width();
  for (const Action & action : actions) {
    if (action.isAvailable) {
      p = ctx->drawString(action.key, p, k_font, Palette::AccentText, Palette::BackgroundHard).translatedBy(KDPoint(space, 0));
      p = ctx->drawString(I18n::translate(action.name), p, k_font, Palette::PrimaryText, Palette::BackgroundHard).translatedBy(KDPoint(2 * space, 0));
    }
  }
}

void ImportController::ContentView::drawResult(KDContext * ctx) const {
  ctx->fillRect(bounds(), Palette::BackgroundHard);
  const Payload & payload = m_controller->m_payload;
  KDCoordinate lineHeight = k_font->glyphSize().height();
  KDCoordinate width = bounds().width() - 2 * k_margin;
  KDCoordinate y = k_titleHeight;
  bool isFormula = payload.type() == Payload::Type::Latex;
  bool isData = payload.type() == Payload::Type::Data;
  if (payload.type() != Payload::Type::None) {
    KDPoint p = ctx->drawString(isFormula ? "LaTeX" : (isData ? I18n::translate(I18n::Message::QRData) : "Python"), KDPoint(k_margin, k_margin), k_font, Palette::AccentText, Palette::BackgroundHard);
    if (!isFormula && payload.name()[0] != 0) {
      p = ctx->drawString(payload.name(), p.translatedBy(KDPoint(2 * k_font->glyphSize().width(), 0)), k_font, Palette::PrimaryText, Palette::BackgroundHard);
      ctx->drawString(".py", p, k_font, Palette::PrimaryText, Palette::BackgroundHard);
    }
    if (isData && m_controller->canInsert()) {
      ctx->drawString(I18n::translate(I18n::Message::QRReplaces), p.translatedBy(KDPoint(2 * k_font->glyphSize().width(), 0)), k_font, Palette::SecondaryText, Palette::BackgroundHard);
    }
  }
  if (m_controller->m_message != I18n::Message::Default) {
    if (isFormula) {
      y = drawWrappedText(ctx, payload.text(), KDRect(k_margin, y, width, k_numberOfSourceRows * lineHeight), Palette::SecondaryText, false) + lineHeight;
    }
    y = drawWrappedText(ctx, I18n::translate(m_controller->m_message), KDRect(k_margin, y, width, 2 * lineHeight), Palette::PrimaryText, true);
    drawWrappedText(ctx, m_controller->m_details, KDRect(k_margin, y, width, 2 * lineHeight), Palette::AccentText, false);
  } else if (isFormula) {
    drawWrappedText(ctx, payload.text(), KDRect(k_margin, y, width, k_numberOfSourceRows * lineHeight), Palette::SecondaryText, false);
    if (m_expressionView.layout().isUninitialized()) {
      char formula[k_formulaSize];
      strlcpy(formula, m_controller->m_formula, k_formulaSize);
      SerializationHelper::ReplaceSystemParenthesesByUserParentheses(formula);
      drawWrappedText(ctx, formula, KDRect(k_margin, y + (k_numberOfSourceRows + 1) * lineHeight, width, 5 * lineHeight), Palette::PrimaryText, false);
    }
  } else {
    const char * line = payload.text();
    int lastRow = m_controller->m_firstRow + numberOfTextRows();
    int maximalLength = width / k_font->glyphSize().width();
    for (int row = 0; row < lastRow; row++) {
      const char * end = strchr(line, '\n');
      if (row >= m_controller->m_firstRow) {
        size_t length = end == nullptr ? strlen(line) : end - line;
        // Not more than what can be seen, without cutting a character
        const char * visibleEnd = line;
        for (int i = 0; i < maximalLength && visibleEnd < line + length; i++) {
          do {
            visibleEnd++;
          } while ((*visibleEnd & 0xC0) == 0x80);
        }
        if (visibleEnd > line) {
          ctx->drawString(line, KDPoint(k_margin, y), k_font, Palette::PrimaryText, Palette::BackgroundHard, visibleEnd - line);
        }
        y += lineHeight;
      }
      if (end == nullptr) {
        break;
      }
      line = end + 1;
    }
  }
  drawFooter(ctx);
}

/* Controller */

ImportController::ImportController() :
  ViewController(nullptr),
  m_view(this),
  m_sender(nullptr),
  m_delegate(nullptr),
  m_dataDelegate(nullptr),
  m_table(),
  m_target(LatexTarget::Calculator),
  m_state(State::Closed),
  m_message(I18n::Message::Default),
  m_formula(""),
  m_details(""),
  m_numberOfRows(0),
  m_firstRow(0)
{
  static_assert(sizeof(sPicture) == ContentView::k_pictureWidth * ContentView::k_pictureHeight * sizeof(KDColor), "sPicture should have the size of the view");
}

void ImportController::configure(InputEventHandler * sender, LatexTarget target, ScriptDelegate * delegate, DataDelegate * dataDelegate) {
  assert(sender != nullptr || delegate != nullptr || dataDelegate != nullptr);
  m_sender = sender;
  m_target = target;
  m_delegate = delegate;
  m_dataDelegate = dataDelegate;
}

void ImportController::viewWillAppear() {
  ViewController::viewWillAppear();
  startScanning();
}

void ImportController::viewDidDisappear() {
  stopScanning();
  m_state = State::Closed;
  // Layouts must not outlive the app
  m_view.expressionView()->setLayout(Layout());
  ViewController::viewDidDisappear();
}

void ImportController::startScanning() {
  m_payload.reset();
  m_payload.setExpectedType(importsOnlyScripts() ? Payload::Type::Python : (importsOnlyData() ? Payload::Type::Data : Payload::Type::None));
  m_message = I18n::Message::Default;
  m_details[0] = 0;
  m_firstRow = 0;
  m_view.expressionView()->setLayout(Layout());
  std::fill(sPicture, sPicture + sizeof(sPicture) / sizeof(KDColor), KDColorBlack);
  if (!Ion::QRScanner::start()) {
    showMessage(I18n::Message::QRNoCamera);
    return;
  }
  m_state = State::Scanning;
  // They make the scan method be called
  Ion::Stereo::setAnalogInputEnabled(true);
  Ion::Stereo::setAnimationEnabled(true);
  m_view.reload();
}

void ImportController::stopScanning() {
  if (m_state == State::Scanning) {
    Ion::QRScanner::stop();
    Ion::Stereo::setAnimationEnabled(false);
    Ion::Stereo::setAnalogInputEnabled(false);
  }
}

void ImportController::showMessage(I18n::Message message) {
  stopScanning();
  m_state = State::Message;
  m_message = message;
  m_view.reload();
}

static void drawGuide(int width, int height, KDColor color) {
  /* The corners of the square where the code should be. In the picture rather
   * than over it, to avoid blinking. */
  constexpr int k_length = 24;
  constexpr int k_thickness = 3;
  int size = height * 3 / 4;
  int left = (width - size) / 2;
  int top = (height - size) / 2;
  for (int y = 0; y < size; y++) {
    int yToSide = std::min(y, size - 1 - y);
    for (int x = 0; x < size; x++) {
      int xToSide = std::min(x, size - 1 - x);
      if (std::min(xToSide, yToSide) < k_thickness && std::max(xToSide, yToSide) < k_length) {
        sPicture[(top + y) * width + left + x] = color;
      }
    }
  }
}

bool ImportController::scan() {
  assert(m_state == State::Scanning);
  bool hasChanged = false;
  if (Ion::QRScanner::getPicture(sPicture, ContentView::k_pictureWidth, ContentView::k_pictureHeight)) {
    // Another color when there is something like a code
    drawGuide(ContentView::k_pictureWidth, ContentView::k_pictureHeight, Ion::QRScanner::hasSeenCode() ? KDColorGreen : KDColorYellow);
    m_view.reloadPicture();
    hasChanged = true;
  }
  static char code[4096]; // The largest QR code has 2953 bytes
  size_t length = Ion::QRScanner::popCode(code, sizeof(code));
  if (length == 0) {
    return hasChanged;
  }
  switch (m_payload.add(code, length)) {
    case Payload::Status::AlreadyKnown:
      return hasChanged;
    case Payload::Status::NewPart:
      m_message = I18n::Message::Default;
      break;
    case Payload::Status::Corrupted:
      m_message = I18n::Message::QRCorrupted;
      break;
    case Payload::Status::TooLong:
      m_message = I18n::Message::QRTooLong;
      break;
    default:
      finishScanning();
  }
  m_view.reload();
  return true;
}

void ImportController::finishScanning() {
  stopScanning();
  m_state = State::Result;
  m_message = I18n::Message::Default;
  const char * text = m_payload.text();
  if (importsOnlyData() != (m_payload.type() == Payload::Type::Data)) {
    showMessage(importsOnlyData() ? I18n::Message::QRNotData : I18n::Message::QRDataElsewhere);
    return;
  }
  if (m_payload.type() != Payload::Type::Latex) {
    m_numberOfRows = std::count(text, text + m_payload.textLength(), '\n');
    if (m_payload.textLength() > 0 && text[m_payload.textLength() - 1] != '\n') {
      m_numberOfRows++;
    }
    constexpr int k_maxNumberOfRows = 999; // Those of a TextArea
    if (m_numberOfRows > k_maxNumberOfRows || m_payload.textLength() == 0) {
      showMessage(m_numberOfRows > 1 ? I18n::Message::QRTooLong : I18n::Message::QRCorrupted);
      return;
    }
    if (importsOnlyData()) {
      I18n::Message error = m_table.parse(text);
      if (error == I18n::Message::Default) {
        error = m_dataDelegate->checkData(&m_table);
      }
      if (error != I18n::Message::Default) {
        showMessage(error);
      }
    }
    return;
  }
  if (importsOnlyScripts()) {
    showMessage(I18n::Message::QRNotAScript);
    return;
  }
  I18n::Message error = ConvertLatex(text, m_target, m_formula, sizeof(m_formula), m_details, sizeof(m_details));
  if (error != I18n::Message::Default) {
    showMessage(error);
    return;
  }
  if (m_target == LatexTarget::Calculator) {
    // The preview is what a layout field would display
    Expression expression = Expression::Parse(m_formula, nullptr);
    if (!expression.isUninitialized()) {
      Layout layout = expression.createLayout(Preferences::sharedPreferences()->displayMode(), PrintFloat::k_numberOfStoredSignificantDigits);
      if (layout.numberOfDescendants(true) >= TextField::maxBufferSize()) {
        showMessage(I18n::Message::QRFormulaTooLong);
        return;
      }
      m_view.expressionView()->setLayout(layout);
    }
  }
}

bool ImportController::canInsert() const {
  if (m_state != State::Result || importsOnlyScripts()) {
    return false;
  }
  if (m_payload.type() != Payload::Type::Python) {
    return true;
  }
  // The console takes a single line, and calculations aren't written in Python
  return m_delegate != nullptr && (m_delegate->isEditingScript() || (m_numberOfRows == 1 && m_payload.textLength() < TextField::maxBufferSize()));
}

bool ImportController::canCreateScript() const {
  return m_state == State::Result && m_payload.type() == Payload::Type::Python;
}

void ImportController::close() {
  Container::activeApp()->dismissModalViewController();
}

void ImportController::insert() {
  if (importsOnlyData()) {
    // The table has to be active again to select its cells
    close();
    m_dataDelegate->importData(&m_table);
    return;
  }
  const char * text = m_payload.type() == Payload::Type::Latex ? m_formula : m_payload.text();
  bool isScript = m_payload.type() == Payload::Type::Python && m_numberOfRows > 1;
  bool success = isScript ? m_delegate->insertLines(m_sender, text) : m_sender->handleEventWithText(text, m_target == LatexTarget::Python, true);
  if (!success) {
    showMessage(I18n::Message::QRNoSpace);
    return;
  }
  close();
}

void ImportController::createScript() {
  using Code::Script;
  using Code::ScriptStore;
  // Find a free name, such as name2 if name is taken
  char name[Payload::k_maxNameSize + 3];
  strlcpy(name, m_payload.name(), Payload::k_maxNameSize);
  bool isFree = true;
  if (name[0] == 0) {
    isFree = Script::DefaultName(name, sizeof(name));
  } else {
    size_t length = strlen(name);
    for (int i = 2; !ScriptStore::ScriptNameIsFree(name) && isFree; i++) {
      int j = length;
      if (i >= 10) {
        name[j++] = '0' + i / 10;
      }
      name[j++] = '0' + i % 10;
      name[j] = 0;
      isFree = i < 99;
    }
  }
  if (m_delegate) {
    m_delegate->willCreateScript();
  }
  Ion::Storage * storage = Ion::Storage::sharedStorage();
  size_t size = Script::StatusSize() + m_payload.textLength() + 1;
  // When it's full, the storage would display its own message over this one
  size_t recordSize = sizeof(Ion::Storage::record_size_t) + strlen(name) + 1 + ScriptStore::k_scriptExtensionLength + 1 + size;
  constexpr char k_status = 1; // Imported by the console, like new scripts
  bool success = isFree
    && recordSize + sizeof(Ion::Storage::record_size_t) <= storage->availableSize()
    && storage->createRecordWithExtension(name, ScriptStore::k_scriptExtension, m_payload.scriptRecord(k_status), size) == Ion::Storage::Record::ErrorStatus::None;
  if (success && importsOnlyScripts()) {
    // The delegate selects the script, so it has to be the active one again
    close();
    m_delegate->didCreateScript(true);
    return;
  }
  if (m_delegate) {
    m_delegate->didCreateScript(success);
  }
  if (success) {
    strlcpy(m_details, name, sizeof(m_details));
    strlcat(m_details, ".py", sizeof(m_details));
  }
  showMessage(success ? I18n::Message::QRSaved : I18n::Message::QRNoSpace);
}

bool ImportController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::Back) {
    close();
    return true;
  }
  if (event == Ion::Events::Alpha || event == Ion::Events::Shift) {
    AppsContainer::sharedAppsContainer()->setShiftAlphaStatus(Ion::Events::ShiftAlphaStatus::Default);
  }
  if (m_state == State::Scanning) {
    // The other keys do nothing, but the ones that leave the app
    return event != Ion::Events::Home && event != Ion::Events::OnOff;
  }
  if (event == Ion::Events::Shift) {
    startScanning();
    return true;
  }
  if (event == Ion::Events::OK || event == Ion::Events::EXE) {
    if (canInsert()) {
      insert();
    } else if (canCreateScript()) {
      createScript();
    } else {
      close();
    }
    return true;
  }
  if (event == Ion::Events::Alpha && canCreateScript()) {
    createScript();
    return true;
  }
  if ((event == Ion::Events::Up || event == Ion::Events::Down) && m_state == State::Result && m_payload.type() != Payload::Type::Latex) {
    int lastFirstRow = std::max(0, m_numberOfRows - m_view.numberOfTextRows());
    int firstRow = m_firstRow + (event == Ion::Events::Down ? 1 : -1);
    if (firstRow >= 0 && firstRow <= lastFirstRow) {
      m_firstRow = firstRow;
      m_view.reload();
    }
    return true;
  }
  return event != Ion::Events::Home && event != Ion::Events::OnOff;
}

}
