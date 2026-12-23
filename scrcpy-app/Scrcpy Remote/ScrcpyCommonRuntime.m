//
//  ScrcpyCommonRuntime.m
//  Scrcpy Remote
//
//  Shared runtime helper required by the statically linked SDL3
//  (SDL is built with CFRunLoopRunInMode -> CFRunLoopRunInMode_fix).
//

#import <Foundation/Foundation.h>
#import <CoreFoundation/CoreFoundation.h>

#define CFRunLoopNormalInterval     0.5f
#define CFRunLoopHandledSourceInterval 0.0002f

CFRunLoopRunResult CFRunLoopRunInMode_fix(CFRunLoopMode mode, CFTimeInterval seconds, Boolean returnAfterSourceHandled) {
    static CFTimeInterval nextLoopInterval = CFRunLoopNormalInterval;
    CFRunLoopRunResult result = CFRunLoopRunInMode(mode, nextLoopInterval, returnAfterSourceHandled);
    if (result == kCFRunLoopRunHandledSource) {
        nextLoopInterval = CFRunLoopHandledSourceInterval;
    } else {
        nextLoopInterval = CFRunLoopNormalInterval;
    }
    return result;
}
