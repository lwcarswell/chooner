#include "PlatformAnnouncer.h"

#import <Cocoa/Cocoa.h>

namespace chooner
{

namespace
{
    bool isVoiceOverRunning()
    {
        CFPropertyListRef value = CFPreferencesCopyAppValue (CFSTR ("voiceOverOnOffKey"),
                                                              CFSTR ("com.apple.universalaccess"));

        if (value == nullptr)
            return false;

        auto result = CFBooleanGetValue ((CFBooleanRef) value);
        CFRelease (value);
        return result;
    }
}

void announceToScreenReader (juce::Component& sourceComponent, const juce::String& text)
{
    if (! isVoiceOverRunning())
        return;

    auto* topLevel = sourceComponent.getTopLevelComponent();

    if (topLevel == nullptr)
        return;

    auto* handle = topLevel->getWindowHandle();

    if (handle == nullptr)
        return;

    NSView* view = (__bridge NSView*) handle;
    id target = view.window != nil ? (id) view.window : (id) view;

    NSString* nsText = [NSString stringWithUTF8String: text.toRawUTF8()];

    NSAccessibilityPostNotificationWithUserInfo (target,
        NSAccessibilityAnnouncementRequestedNotification,
        @{ NSAccessibilityAnnouncementKey: nsText,
           NSAccessibilityPriorityKey: @(NSAccessibilityPriorityHigh) });
}

}
