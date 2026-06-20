#pragma once

#include <string>

#include "activities/Activity.h"

// Fetches and displays a random cat fact from catfact.ninja.
// Requires WiFi; prompts for a network if not already connected.
class CatFactsActivity final : public Activity {
 public:
  explicit CatFactsActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("CatFacts", renderer, mappedInput) {}

  void onEnter() override;
  void onExit() override;
  void loop() override;
  bool skipLoopDelay() override { return state == FETCHING; }
  void render(RenderLock&&) override;

 private:
  enum State { FETCHING, SUCCESS, FAILED, NO_WIFI };
  State state = FETCHING;
  std::string factText;
  bool shouldTearDownWifiOnExit = false;

  void fetchFact();
  void launchWifiSelection();
  void onWifiSelectionComplete(bool connected);
};
