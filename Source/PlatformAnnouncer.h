#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace chooner
{

/** Announces text to the platform screen reader.

    On macOS this is implemented separately from juce::AccessibilityHandler::
    postAnnouncement(), which posts to [NSApp mainWindow] — inside a DAW, that
    is the host's own window, not necessarily this plugin editor's window, so
    the announcement can silently go nowhere VoiceOver is looking. Anchoring
    the announcement to sourceComponent's own top-level window instead fixes
    that. Other platforms fall back to the standard JUCE API, which has no
    equivalent "wrong window" issue (e.g. on Windows it speaks directly via
    SAPI rather than routing through a specific UI element).
*/
void announceToScreenReader (juce::Component& sourceComponent, const juce::String& text);

}
