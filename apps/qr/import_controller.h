#ifndef QR_IMPORT_CONTROLLER_H
#define QR_IMPORT_CONTROLLER_H

#include "data_table.h"
#include "latex.h"
#include "payload.h"
#include <apps/i18n.h>
#include <escher.h>

namespace QR {

// The row of the toolboxes
constexpr ToolboxMessageTree ImportLeaf = ToolboxMessageTree::Leaf(I18n::Message::QRImport, I18n::Message::QRImportDescription);

// What only the Python app knows
class ScriptDelegate {
public:
  /* The edited script takes all the free space of the storage: give it back
   * before creating another one. */
  virtual void willCreateScript() = 0;
  virtual void didCreateScript(bool success) = 0;
  virtual bool isEditingScript() const = 0; // Rather than using the console
  // Only when a script is edited. Return false if there is no room.
  virtual bool insertLines(InputEventHandler * editor, const char * text) = 0;
};

/* Without a sender, there is nowhere to insert anything: only scripts can be
 * imported, and the view closes once one has been created. */
void OpenImportController(InputEventHandler * sender, LatexTarget target, ScriptDelegate * delegate);
// Only a table of numbers can be imported
void OpenDataImportController(DataDelegate * delegate);
bool HandleEventOnImportLeaf(Ion::Events::Event event, const MessageTree * node, InputEventHandler * sender, LatexTarget target, ScriptDelegate * delegate = nullptr);

/* Shows what the camera sees until something has been read, then the result and
 * what can be done with it. */

class ImportController : public ViewController {
public:
  ImportController();
  // See OpenImportController
  void configure(InputEventHandler * sender, LatexTarget target, ScriptDelegate * delegate, DataDelegate * dataDelegate = nullptr);
  /* To be called many times per second. Return true if the view has changed. */
  bool scan();
  bool isScanning() const { return m_state == State::Scanning; }
  // ViewController
  View * view() override { return &m_view; }
  void viewWillAppear() override;
  void viewDidDisappear() override;
  TELEMETRY_ID("QRImport");
  // Responder
  bool handleEvent(Ion::Events::Event event) override;
private:
  enum class State {
    Closed,
    Scanning,
    Result,
    // Nothing else can be done with what has been read
    Message
  };

  class ContentView : public View {
  public:
    static constexpr int k_pictureHeight = 216;
    static constexpr int k_pictureWidth = 288;
    ContentView(ImportController * controller) : m_controller(controller) {}
    ExpressionView * expressionView() { return &m_expressionView; }
    void reload();
    void reloadPicture() { markRectAsDirty(pictureFrame()); }
    int numberOfTextRows() const;
    void drawRect(KDContext * ctx, KDRect rect) const override;
  private:
    static constexpr KDCoordinate k_margin = 3;
    static constexpr KDCoordinate k_titleHeight = 20;
    static constexpr KDCoordinate k_footerHeight = 32;
    static constexpr int k_numberOfSourceRows = 4;
    static constexpr const KDFont * k_font = KDFont::SmallFont;
    KDRect pictureFrame() const { return KDRect(k_margin, k_margin, k_pictureWidth, k_pictureHeight); }
    int numberOfSubviews() const override { return 1; }
    View * subviewAtIndex(int index) override { return &m_expressionView; }
    void layoutSubviews(bool force = false) override;
    void drawScanner(KDContext * ctx) const;
    void drawResult(KDContext * ctx) const;
    void drawFooter(KDContext * ctx) const;
    // Return the ordinate below the text
    KDCoordinate drawWrappedText(KDContext * ctx, const char * text, KDRect rect, KDColor color, bool wrapWords) const;
    ImportController * m_controller;
    ExpressionView m_expressionView;
  };

  static constexpr int k_formulaSize = TextField::maxBufferSize();
  static constexpr int k_commandSize = 40;

  void startScanning();
  void stopScanning();
  void finishScanning();
  void showMessage(I18n::Message message);
  void close();
  bool importsOnlyData() const { return m_dataDelegate != nullptr; }
  bool importsOnlyScripts() const { return m_sender == nullptr && !importsOnlyData(); }
  bool canInsert() const;
  bool canCreateScript() const;
  void insert();
  void createScript();

  ContentView m_view;
  Payload m_payload;
  InputEventHandler * m_sender;
  ScriptDelegate * m_delegate;
  DataDelegate * m_dataDelegate;
  DataTable m_table;
  LatexTarget m_target;
  State m_state;
  I18n::Message m_message; // Default if there is none
  char m_formula[k_formulaSize];
  char m_details[k_commandSize]; // Shown after the message
  int m_numberOfRows;
  int m_firstRow; // Scrolling
};

}

#endif
