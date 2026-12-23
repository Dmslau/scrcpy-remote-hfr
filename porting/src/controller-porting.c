//
//  controller-porting.c
//  scrcpy-mobile
//
//  Created by Ethan on 2022/6/2.
//

// include time
#include <sys/time.h>

#define sc_controller_push_msg(...)     sc_controller_push_msg_hijack(__VA_ARGS__)

#include "controller.c"

#undef sc_controller_push_msg

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

// Defined in screen-porting.m
#import "screen.h"
struct sc_screen *
sc_screen_current_screen(struct sc_screen *screen);

// If a touch-move for the same pointer is already waiting in the control
// queue, overwrite it in place instead of piling up another move. This keeps
// the newest coordinate for the next socket write without increasing latency
// when the ADB link briefly backs up.
static bool sc_coalesce_queued_touch_move(struct sc_controller *controller,
                                          const struct sc_control_msg *msg) {
    if (msg->type != SC_CONTROL_MSG_TYPE_INJECT_TOUCH_EVENT
            || msg->inject_touch_event.action != AMOTION_EVENT_ACTION_MOVE) {
        return false;
    }

    bool replaced = false;
    sc_mutex_lock(&controller->mutex);
    size_t size = sc_vecdeque_size(&controller->queue);
    for (size_t i = size; i > 0; --i) {
        size_t index = (controller->queue.origin + i - 1) % controller->queue.cap;
        struct sc_control_msg *queued = &controller->queue.data[index];
        if (queued->type == SC_CONTROL_MSG_TYPE_INJECT_TOUCH_EVENT
                && queued->inject_touch_event.action == AMOTION_EVENT_ACTION_MOVE
                && queued->inject_touch_event.pointer_id
                        == msg->inject_touch_event.pointer_id) {
            *queued = *msg;
            replaced = true;
            break;
        }
    }
    sc_mutex_unlock(&controller->mutex);
    return replaced;
}

// Fix negative point values and larger than screen size
bool sc_controller_push_msg(struct sc_controller *controller,
                            struct sc_control_msg *msg) {
    if (msg->type == SC_CONTROL_MSG_TYPE_INJECT_TOUCH_EVENT) {
      	// log current touch event with time and position
        struct timeval tv;
        gettimeofday(&tv, NULL);
        // printf("inject_touch_event: %ld.%06ld, x=%d, y=%d\n", tv.tv_sec, tv.tv_usec,
        //       msg->inject_touch_event.position.point.x, msg->inject_touch_event.position.point.y);

        // x/y is negative
        msg->inject_touch_event.position.point.x = MAX(msg->inject_touch_event.position.point.x, 0);;
        msg->inject_touch_event.position.point.y = MAX(msg->inject_touch_event.position.point.y, 0);
        
        // x/y exceed max frame size
        struct sc_screen *screen = sc_screen_current_screen(NULL);
        if (screen != NULL) {
            struct sc_size screen_size;
            screen_size.width = screen->frame->width;
            screen_size.height = screen->frame->height;

			msg->inject_touch_event.position.point.x = MIN(msg->inject_touch_event.position.point.x, screen_size.width);
            msg->inject_touch_event.position.point.y = MIN(msg->inject_touch_event.position.point.y, screen_size.height);
        }
    }
    
    if (sc_coalesce_queued_touch_move(controller, msg)) {
        return true;
    }

    return sc_controller_push_msg_hijack(controller, msg);
}
