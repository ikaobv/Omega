#ifndef SHARED_TOOLBOX_HELPERS_H
#define SHARED_TOOLBOX_HELPERS_H

#include <apps/i18n.h>
#include <escher/toolbox_message_tree.h>
#include <ion/events.h>

namespace Shared {
namespace ToolboxHelpers {

int CursorIndexInCommandText(const char * text);
/* Returns the index of the cursor position in a command, which is the smallest
 * index between :
 *   - After the first open parenthesis
 *   - The end of the text */


void TextToInsertForCommandMessage(I18n::Message message, char * buffer, int bufferSize, bool replaceArgsWithEmptyChar = false);
void TextToInsertForCommandText(const char * command, int commandLength, char * buffer, int bufferSize, bool replaceArgsWithEmptyChar = false);
/* Removes the arguments from a command:
 *  - Removes text between parentheses or brackets, except commas */

#if ION_TOUCH_KEYBOARD
// The row that switches between the calculator keys and the QWERTY keyboard
constexpr ToolboxMessageTree TouchKeyboardLeaf = ToolboxMessageTree::Leaf(I18n::Message::TouchKeyboard, I18n::Message::TouchKeyboardDescription);
bool HandleEventOnTouchKeyboardLeaf(Ion::Events::Event event, const MessageTree * node);
#endif

}
}

#endif
