#include "CatFactsActivity.h"

#include <ArduinoJson.h>
#include <GfxRenderer.h>
#include <I18n.h>
#include <Logging.h>
#include <WiFi.h>

#include <string>

#include "MappedInputManager.h"
#include "activities/network/WifiSelectionActivity.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include "network/HttpDownloader.h"

static constexpr char CAT_FACT_URL[] = "https://catfact.ninja/fact";

void CatFactsActivity::onEnter() {
  Activity::onEnter();
  factText.clear();
  state = FETCHING;

  if (WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress(0, 0, 0, 0)) {
    requestUpdate();
    return;
  }

  shouldTearDownWifiOnExit = true;
  launchWifiSelection();
}

void CatFactsActivity::onExit() {
  Activity::onExit();

  if (shouldTearDownWifiOnExit && WiFi.getMode() != WIFI_MODE_NULL) {
    WiFi.disconnect(false);
    delay(30);
    WiFi.mode(WIFI_OFF);
  }
}

void CatFactsActivity::launchWifiSelection() {
  startActivityForResult(std::make_unique<WifiSelectionActivity>(renderer, mappedInput),
                         [this](const ActivityResult& result) { onWifiSelectionComplete(!result.isCancelled); });
}

void CatFactsActivity::onWifiSelectionComplete(const bool connected) {
  if (!connected) {
    finish();
    return;
  }
  state = FETCHING;
  requestUpdate();
}

void CatFactsActivity::fetchFact() {
  if (WiFi.status() != WL_CONNECTED) {
    LOG_ERR("CATFACTS", "WiFi not connected");
    state = NO_WIFI;
    requestUpdate();
    return;
  }

  std::string body;
  if (!HttpDownloader::fetchUrl(CAT_FACT_URL, body)) {
    LOG_ERR("CATFACTS", "HTTP fetch failed");
    state = FAILED;
    requestUpdate();
    return;
  }

  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, body);
  if (err) {
    LOG_ERR("CATFACTS", "JSON parse error: %s", err.c_str());
    state = FAILED;
    requestUpdate();
    return;
  }

  const char* fact = doc["fact"];
  if (!fact) {
    LOG_ERR("CATFACTS", "No 'fact' key in response");
    state = FAILED;
    requestUpdate();
    return;
  }

  factText = fact;
  state = SUCCESS;
  requestUpdate();
}

void CatFactsActivity::loop() {
  if (state == FETCHING) {
    // Render the "Fetching..." screen first, then block on the HTTP request.
    requestUpdateAndWait();
    fetchFact();
    return;
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    finish();
    return;
  }

  if (state == SUCCESS && mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    state = FETCHING;
    requestUpdate();
  }
}

void CatFactsActivity::render(RenderLock&&) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const int pageWidth = renderer.getScreenWidth();
  const int pageHeight = renderer.getScreenHeight();

  renderer.clearScreen();
  GUI.drawHeader(renderer, Rect{0, metrics.topPadding, pageWidth, metrics.headerHeight}, tr(STR_CAT_FACTS));

  const int contentTop = metrics.topPadding + metrics.headerHeight + 20;
  const int contentBottom = pageHeight - metrics.buttonHintsHeight - 20;
  const int contentHeight = contentBottom - contentTop;
  const int margin = 20;
  const int maxWidth = pageWidth - margin * 2;
  const int midY = (contentTop + contentBottom) / 2;

  switch (state) {
    case FETCHING:
      renderer.drawCenteredText(UI_12_FONT_ID, midY, tr(STR_CAT_FACT_FETCHING));
      break;
    case NO_WIFI:
      renderer.drawCenteredText(UI_12_FONT_ID, midY, tr(STR_CAT_FACT_NO_WIFI));
      break;
    case FAILED:
      renderer.drawCenteredText(UI_12_FONT_ID, midY, tr(STR_CAT_FACT_FAILED));
      break;
    case SUCCESS: {
      const int lineHeight = renderer.getLineHeight(UI_12_FONT_ID);
      const int maxLines = (lineHeight > 0) ? (contentHeight / lineHeight) : 1;
      const auto lines = renderer.wrappedText(UI_12_FONT_ID, factText.c_str(), maxWidth, maxLines);
      int y = contentTop + renderer.getFontAscenderSize(UI_12_FONT_ID);
      for (const auto& line : lines) {
        renderer.drawText(UI_12_FONT_ID, margin, y, line.c_str());
        y += lineHeight;
      }
      break;
    }
  }

  if (state == SUCCESS) {
    const auto labels = mappedInput.mapLabels(tr(STR_BACK), tr(STR_CAT_FACT_REFRESH), "", "");
    GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  } else if (state != FETCHING) {
    const auto labels = mappedInput.mapLabels(tr(STR_BACK), "", "", "");
    GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  }

  renderer.displayBuffer();
}
