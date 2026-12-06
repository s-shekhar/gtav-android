// The trainer page of the settings menu (Dear ImGui): switches and buttons that post requests to the
// trainer (trainer.h). Drawn inside the menu's window, which does the layout and the controller
// navigation (D-pad moves, A presses), so everything here is a plain checkbox or button.
#pragma once

namespace gtav::native::trainer_menu {

// Render thread, between the menu window's Begin and End.
void DrawContents();

}  // namespace gtav::native::trainer_menu
