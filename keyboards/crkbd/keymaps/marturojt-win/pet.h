#pragma once

// Draws the pup on the OLED. Call it from oled_task_user() on the half that
// shows the pet (here, the slave). Needs SPLIT_ACTIVITY_ENABLE on split boards.
void pet_render(void);
