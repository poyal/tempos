#include "api_fixture.h"
#include "calendar.h"
using namespace tempos;
extern void check(bool, const char *);
void apiMockTests() {
  auto root = std::filesystem::temp_directory_path() / (L"tempos-api-mock-" + newId());
  Store store(root);
  HttpClient http(mockApi(root));
  check(http.request(L"api.open-meteo.com", L"/unexpected").error == ERROR_ACCESS_DENIED,
        "Unregistered mock API endpoint fails without live fallback");
  check(http.request(L"api.open-meteo.com", L"/v1/forecast?latitude=0").ok(),
        "Registered weather mock uses the normal HTTP boundary");
  const std::string clientId = "mock-client.apps.googleusercontent.com";
  const std::string nextClientId = "new-client.apps.googleusercontent.com";
  CalendarService calendar(store, http, false, mockBrowser(root));
  calendar.connect(clientId, "", {});
  check(calendar.account().connected && calendar.account().calendars.size() == 1,
        "Mock OAuth loopback callback and token exchange connect the real calendar service");
  Widget widget;
  widget.kind = Kind::Calendar;
  atomicWrite(root / L"api-scenario.json", R"({"calendar":"pages"})");
  auto data = calendar.read(widget, {});
  check(data.status == Status::Ready && data.calendar->events.size() == 2,
        "Mock calendar pagination passes through the real event parser");
  atomicWrite(root / L"api-scenario.json", R"({"calendar":"malformed"})");
  data = calendar.read(widget, {});
  check(data.status == Status::Stale && data.calendar->events.size() == 2,
        "Malformed mock response preserves the actual private cache");
  auto cache = store.loadPrivate(L"calendar-events");
  auto legacy = cache;
  legacy.erase("connection");
  legacy.erase("selection");
  store.savePrivate(L"calendar-events", legacy);
  check(calendar.read(widget, {}).calendar->events.empty(), "Unscoped legacy calendar cache is ignored");
  store.savePrivate(L"calendar-events", cache);
  auto mock = mockApi(root);
  HttpClient replacement([&](const auto &host, const auto &path, const auto &method, const auto &body,
                             const auto &headers, auto stop) {
    if (host == L"oauth2.googleapis.com" && path == L"/token" && method == L"POST")
      return Response{200, 0, R"({"access_token":"replacement","refresh_token":"replacement-refresh"})", 0};
    return mock(host, path, method, body, headers, stop);
  });
  CalendarService reconnect(store, replacement, false, mockBrowser(root));
  reconnect.connect(nextClientId, "new-secret", {});
  check(store.secret(L"calendar-refresh") == "mock-refresh" && store.secret(L"calendar-client") == clientId &&
            store.secret(L"calendar-client-secret").empty() && reconnect.account().calendars.size() == 1,
        "Failed calendar discovery keeps the previous account's credentials");
  atomicWrite(root / L"api-scenario.json", "{}");
  reconnect.connect(nextClientId, "new-secret", {});
  check(store.secret(L"calendar-refresh") == "replacement-refresh" && store.secret(L"calendar-events").empty(),
        "A successful reconnect discards the previous account's events");
  store.savePrivate(L"calendar-events", cache);
  atomicWrite(root / L"api-scenario.json", R"({"calendar":"malformed"})");
  CalendarService restarted(store, replacement);
  check(restarted.read(widget, {}).calendar->events.empty(),
        "A different account with identical calendar IDs cannot see the previous cache after restart");
  calendar.disconnect();
  check(store.secret(L"calendar-refresh").empty() && store.secret(L"calendar-events").empty(),
        "Mock API disconnect removes account secrets and event cache");
  atomicWrite(root / L"api-scenario.json", R"({"authorization":"denied"})");
  calendar.connect(clientId, "", {});
  check(!calendar.account().connected, "Mock authorization denial does not connect an account");
}
