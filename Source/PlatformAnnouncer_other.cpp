#include "PlatformAnnouncer.h"

namespace chooner
{

void announceToScreenReader (juce::Component&, const juce::String& text)
{
    juce::AccessibilityHandler::postAnnouncement (text, juce::AccessibilityHandler::AnnouncementPriority::high);
}

}
