#include "page.h"

const char* pageTitle(DisplayPage page) {
    switch (page) {
        case DisplayPage::Home:      return "Home";
        case DisplayPage::Overview:  return "Overview";
        case DisplayPage::Sonde:     return "Sonde";
        case DisplayPage::Recovery:  return "Recovery";
        case DisplayPage::LocalGps:  return "Local GPS";
        case DisplayPage::Logging:   return "Logging";
        case DisplayPage::Settings:  return "Settings";
        case DisplayPage::Frequency: return "Frequency";
        case DisplayPage::Online:    return "Online";
        case DisplayPage::Help:      return "Help";
        case DisplayPage::HelpIcons: return "Icons";
        case DisplayPage::About:     return "About";
    }
    return "SondeDeck";
}
