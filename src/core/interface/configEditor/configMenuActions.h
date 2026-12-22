#ifndef INTERFACE_CONFIGEDITOR_CONFIGMENUACTIONS_H_
#define INTERFACE_CONFIGEDITOR_CONFIGMENUACTIONS_H_

void restartConfigAllActions();
void initConfigValuesAfterReadConfig();

void setDisplayBrightness();
void setDisplayTheme();
void setDisplayFont();
void refreshThemeAndFontMenuOptions();
void setPadsBrightness();

void setPadBoardValues();
void setAntialiasingEnable();
void setLimiterMode();
void setSendsMode();
void setHeadroomMode();
void setSnapToZeroMode();
void applyProjectMaxTracks();
void setMaxTracks();

void setMetronomValues();
void setSlaveClockCompValue();
// yiphop: Config > MIDI > MIDI device and Port (yiphopMidi.h).
void setMidiDevice();
void setMidiPort();


void setFunctionKey1();
void setFunctionKey2();
void setFunctionKey3();
void setFunctionKey4();
void setFunctionKey5();
void setFunctionKey6();
void setFunctionKey7();
void setFunctionKey8();

void resetConfigShowPopup();

#endif /* INTERFACE_CONFIGEDITOR_CONFIGMENUACTIONS_H_ */
