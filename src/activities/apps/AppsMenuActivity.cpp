#include "AppsMenuActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>

#include <string>

#include "CatFactsActivity.h"
#include "MappedInputManager.h"
#include "components/UITheme.h"
#include "fontIds.h"

static constexpr int kAppCount = 1;

void AppsMenuActivity::onEnter() {
  Activity::onEnter();
  selectorIndex = 0;
  requestUpdate();
}

void AppsMenuActivity::onExit() { Activity::onExit(); }

void AppsMenuActivity::loop() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    finish();
    return;
  }

  if (mappedInput.wasPressed(MappedInputManager::Button::Down)) {
    selectorIndex = (selectorIndex + 1) % kAppCount;
    requestUpdate();
  }
  if (mappedInput.wasPressed(MappedInputManager::Button::Up)) {
    selectorIndex = (selectorIndex + kAppCount - 1) % kAppCount;
    requestUpdate();
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    onCatFactsOpen();
  }
}

void AppsMenuActivity::onCatFactsOpen() {
  startActivityForResult(std::make_unique<CatFactsActivity>(renderer, mappedInput),
                         [this](const ActivityResult&) { requestUpdate(); });
}

void AppsMenuActivity::render(RenderLock&&) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const int pageWidth = renderer.getScreenWidth();
  const int pageHeight = renderer.getScreenHeight();

  renderer.clearScreen();
  GUI.drawHeader(renderer, Rect{0, metrics.topPadding, pageWidth, metrics.headerHeight}, tr(STR_APPS));

  const int menuTop = metrics.topPadding + metrics.headerHeight;
  const int menuHeight = pageHeight - menuTop - metrics.buttonHintsHeight;

  GUI.drawButtonMenu(
      renderer, Rect{0, menuTop, pageWidth, menuHeight}, kAppCount, selectorIndex,
      [](int /*index*/) { return std::string(tr(STR_CAT_FACTS)); },
      [](int /*index*/) -> UIIcon { return Book; });

  const auto labels = mappedInput.mapLabels(tr(STR_BACK), tr(STR_SELECT), tr(STR_DIR_UP), tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);

  renderer.displayBuffer();
}
