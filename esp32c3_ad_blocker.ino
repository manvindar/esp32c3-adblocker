/*
 * ESP32C3 Ad Blocker - DNS-based Network Ad Blocking
 * Optimized for ESP32C3 RISC-V microcontroller
 */

#include <WiFi.h>
#include <WiFiUdp.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <ESPmDNS.h>

// ============================================================================
// CONFIGURATION
// ============================================================================
const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const unsigned int DNS_PORT = 53;
const unsigned int WEB_PORT = 80;

// Blocklist source for manual refresh (StevenBlack hosts)
const char* BLOCKLIST_URL = "https://raw.githubusercontent.com/StevenBlack/hosts/master/hosts";

#define MAX_DOMAINS     800
#define MAX_DOMAIN_LEN  64
#define DNS_BUF_SIZE    512
#define RECENT_LOG_SIZE 20

// ============================================================================
// BUILT-IN BLOCKLIST (stored in flash, not RAM) - top ad/tracking domains
// ============================================================================
const char* const BUILTIN_DOMAINS[] PROGMEM = {
  // Google ads & tracking
  "pagead2.googlesyndication.com", "adservice.google.com", "googleads.g.doubleclick.net",
  "ad.doubleclick.net", "ads.doubleclick.net", "googleadservices.com",
  "www.googleadservices.com", "pagead.googlesyndication.com", "afs.googlesyndication.com",
  "partner.googleadservices.com", "google-analytics.com", "www.google-analytics.com",
  "ssl.google-analytics.com", "analytics.google.com", "tagmanager.google.com",
  "googletagmanager.com", "www.googletagmanager.com", "googletagservices.com",
  "googlesyndication.com", "tpc.googlesyndication.com",
  // Facebook tracking
  "pixel.facebook.com", "an.facebook.com", "ads.facebook.com",
  "connect.facebook.net",
  // Amazon ads
  "aax.amazon-adsystem.com", "z-na.amazon-adsystem.com", "aax-us-east.amazon-adsystem.com",
  "fls-na.amazon-adsystem.com", "aan.amazon.com",
  // Microsoft/Bing ads
  "ads.msn.com", "adnxs.com", "adnexus.net", "bat.bing.com",
  // Ad networks
  "doubleclick.net", "s0.2mdn.net",
  "z.moatads.com", "moatads.com", "ads.pubmatic.com", "pubmatic.com",
  "openx.net", "us-u.openx.net", "prebid.org",
  "rubiconproject.com", "fastclick.net", "optimizely.com",
  "cdn.optimizely.com", "app.link", "app-measurement.com",
  "serving-sys.com", "bs.serving-sys.com", "s.adroll.com",
  "d.adroll.com", "media.net", "contextweb.com",
  "revcontent.com", "taboola.com", "cdn.taboola.com",
  "trc.taboola.com", "outbrain.com", "widgets.outbrain.com",
  "log.outbrain.com", "criteo.com", "cas.criteo.com",
  "bidswitch.net", "sharethrough.com", "advertising.com",
  "adtech.de", "adform.net", "track.adform.net",
  "smaato.net", "ads.yahoo.com", "analytics.yahoo.com",
  "gemini.yahoo.com", "adap.tv", "ads.yieldmo.com",
  // Tracking & analytics
  "scorecardresearch.com", "sb.scorecardresearch.com",
  "b.scorecardresearch.com", "beacon.krxd.net", "cdn.krxd.net",
  "quantserve.com", "pixel.quantserve.com", "edge.quantserve.com",
  "segment.io", "cdn.segment.io", "api.segment.io",
  "mixpanel.com", "api.mixpanel.com", "cdn.mxpnl.com",
  "hotjar.com", "static.hotjar.com", "script.hotjar.com",
  "mouseflow.com", "crazyegg.com", "luckyorange.com",
  "fullstory.com", "rs.fullstory.com", "clarity.ms",
  "newrelic.com", "bam.nr-data.net", "js-agent.newrelic.com",
  "demdex.net", "dpm.demdex.net",
  "omtrdc.net", "2o7.net", "data.flurry.com",
  "adcolony.com", "ads.mopub.com", "mopub.com",
  // Malware/phishing common
  "tracking.klclick.com", "adskeeper.co.uk",
  "cdn.districtm.io", "ads.stickyadstv.com", "match.adsrvr.org",
  "adsrvr.org", "pixel.adsafeprotected.com", "static.adsafeprotected.com",
  "ib.adnxs.com", "secure.adnxs.com",
  // Popup / redirect ads
  "popads.net", "popcash.net", "propellerads.com",
  "adcash.com", "admaven.com", "hilltopads.net",
  "exoclick.com", "exosrv.com", "juicyads.com",
  "trafficjunky.com", "trafficfactory.biz",
  // Mobile ad SDKs
  "inmobi.com", "ads.inmobi.com",
  "unityads.unity3d.com", "config.unityads.unity3d.com",
  "applovin.com", "d.applvn.com", "vungle.com",
  "ads.vungle.com", "chartboost.com", "live.chartboost.com",
  "ironsrc.com", "supersonicads.com",
  // Social media trackers
  "ads.twitter.com", "static.ads-twitter.com", "analytics.twitter.com",
  "ads.linkedin.com", "ads.pinterest.com", "ads.reddit.com",
  "ads.tiktok.com", "analytics.tiktok.com",
  "ads.snapchat.com", "sc-static.net",
  // Other trackers
  "adserver.yahoo.com",
  "widgets.wp.com", "pixel.wp.com", "stats.wp.com",
  "s.amazon-adsystem.com", "c.amazon-adsystem.com",
  "adsymptotic.com", "tiqcdn.com", "tags.tiqcdn.com",
  "cdn.branch.io", "branch.io", "app.adjust.com",
  "appsflyer.com", "t.appsflyer.com", "launches.appsflyer.com",
  "kochava.com", "control.kochava.com",
  "amplitude.com", "api.amplitude.com", "cdn.amplitude.com",
  "braze.com", "sdk.iad-01.braze.com",
  // Common annoyances
  "static.chartbeat.com", "ping.chartbeat.net",
  "bluekai.com", "stags.bluekai.com", "tags.bluekai.com",
  "turn.com", "ad.turn.com",
  "casalemedia.com", "dsp.casalemedia.com",
  "lijit.com", "assets.adobedtm.com",
  "eum-appdynamics.com", "zedo.com",
  "intellitxt.com", "kontera.com", "vibrantmedia.com",
  "undertone.com", "yieldmanager.com",
  "clicktale.net", "cdn.clicktale.net",
  "bounceexchange.com", "bouncex.net",
  "tynt.com", "cdn.tynt.com",
  "buysellads.com", "carbonads.com", "carbonads.net",
  "ethicalads.io",
  // Crypto miners
  "coin-hive.com", "coinhive.com", "authedmine.com",
  "crypto-loot.com", "cryptoloot.pro", "minero.cc"
};
#define BUILTIN_COUNT (sizeof(BUILTIN_DOMAINS) / sizeof(BUILTIN_DOMAINS[0]))

// ============================================================================
// GLOBALS
// ============================================================================
WiFiUDP dnsServer;
WebServer webServer(WEB_PORT);

char domains[MAX_DOMAINS][MAX_DOMAIN_LEN];
uint8_t domainLens[MAX_DOMAINS];
uint16_t domainOrder[MAX_DOMAINS];
bool domainIndexDirty = true;
int domainCount = 0;

unsigned long totalQueries = 0, blockedQueries = 0, allowedQueries = 0;
unsigned long lastWifiCheck = 0;
IPAddress deviceIP;
IPAddress dns1(8, 8, 8, 8), dns2(1, 1, 1, 1);

struct QueryLog { char domain[MAX_DOMAIN_LEN]; bool blocked; unsigned long ts; };
QueryLog queryLog[RECENT_LOG_SIZE];
int logIdx = 0;

bool forceRefresh = false, isUpdating = false, stopUpdate = false;

static inline char toLowerAscii(char c) {
  return (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c;
}

void rebuildDomainIndex() {
  for (int i = 0; i < domainCount; i++) {
    domainOrder[i] = (uint16_t)i;
  }

  for (int i = 1; i < domainCount; i++) {
    uint16_t key = domainOrder[i];
    int j = i - 1;
    while (j >= 0) {
      uint16_t cur = domainOrder[j];
      int c = strcmp(domains[cur], domains[key]);
      if (c <= 0) break;
      domainOrder[j + 1] = cur;
      j--;
    }
    domainOrder[j + 1] = key;
  }

  domainIndexDirty = false;
}

bool binarySearchDomain(const char* key, uint8_t keyLen) {
  if (domainCount <= 0) return false;
  if (domainIndexDirty) rebuildDomainIndex();

  int lo = 0;
  int hi = domainCount - 1;
  while (lo <= hi) {
    int mid = lo + ((hi - lo) >> 1);
    uint16_t idx = domainOrder[mid];
    uint8_t len = domainLens[idx];

    int cmp;
    if (keyLen == len) {
      cmp = memcmp(key, domains[idx], keyLen);
    } else {
      cmp = (keyLen < len) ? -1 : 1;
    }

    if (cmp == 0) return true;
    if (cmp < 0) hi = mid - 1;
    else lo = mid + 1;
  }
  return false;
}

// ============================================================================
// SETUP
// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\n=== ESP32C3 Ad Blocker ===");

  // Connect WiFi
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int att = 0;
  while (WiFi.status() != WL_CONNECTED && att++ < 40) { delay(500); Serial.print("."); }
  if (WiFi.status() != WL_CONNECTED) { Serial.println("\nWiFi FAIL"); delay(3000); ESP.restart(); }
  deviceIP = WiFi.localIP();
  Serial.printf("\nIP: %s | Free: %lu bytes\n", deviceIP.toString().c_str(), ESP.getFreeHeap());

  MDNS.begin("adblocker");

  // Load built-in blocklist from flash into RAM
  loadBuiltinDomains();
  Serial.printf("Loaded %d built-in domains\n", domainCount);

  // Start DNS
  if (!dnsServer.begin(DNS_PORT)) { Serial.println("DNS FAIL"); ESP.restart(); }
  Serial.printf("DNS on port %d - set your device DNS to %s\n", DNS_PORT, deviceIP.toString().c_str());

  // Start web server
  setupWeb();
  webServer.begin();

  // Init query log
  memset(queryLog, 0, sizeof(queryLog));

  Serial.printf("Ready! %d domains blocked, %lu bytes free\n", domainCount, ESP.getFreeHeap());
}

// ============================================================================
// LOOP
// ============================================================================
void loop() {
  handleDNS();
  webServer.handleClient();

  if (millis() - lastWifiCheck > 30000) {
    if (WiFi.status() != WL_CONNECTED) {
      WiFi.disconnect(); WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
      unsigned long s = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - s < 10000) delay(500);
      if (WiFi.status() == WL_CONNECTED) deviceIP = WiFi.localIP();
    }
    lastWifiCheck = millis();
  }

  if (forceRefresh && !isUpdating) {
    forceRefresh = false;
    stopUpdate = false;
    fetchRemoteBlocklist();
  }

  // Heartbeat
  static unsigned long hb = 0;
  if (millis() - hb > 15000) {
    Serial.printf("[HB] %lus | Q:%lu B:%lu | Dom:%d | Heap:%lu\n",
      millis()/1000, totalQueries, blockedQueries, domainCount, ESP.getFreeHeap());
    hb = millis();
  }
}

// ============================================================================
// BLOCKLIST
// ============================================================================
void loadBuiltinDomains() {
  domainCount = 0;
  for (int i = 0; i < (int)BUILTIN_COUNT && domainCount < MAX_DOMAINS; i++) {
    const char* d = BUILTIN_DOMAINS[i];
    size_t len = d ? strlen(d) : 0;
    if (len >= 3 && len < (size_t)MAX_DOMAIN_LEN) {
      strncpy(domains[domainCount], d, MAX_DOMAIN_LEN - 1);
      domains[domainCount][MAX_DOMAIN_LEN - 1] = '\0';
      for (char* p = domains[domainCount]; *p; p++) *p = toLowerAscii(*p);
      domainLens[domainCount] = (uint8_t)strlen(domains[domainCount]);
      domainCount++;
    }
  }
  domainIndexDirty = true;
}

bool isDupe(const char* d) {
  size_t dlen = strlen(d);
  for (int i = 0; i < domainCount; i++) {
    if (domainLens[i] != dlen) continue;
    if (strcasecmp(domains[i], d) == 0) return true;
  }
  return false;
}

void addDomain(const char* d) {
  if (domainCount >= MAX_DOMAINS || strlen(d) < 3 || strlen(d) >= (size_t)MAX_DOMAIN_LEN) return;
  if (strcmp(d, "localhost") == 0 || strcmp(d, "localhost.localdomain") == 0 ||
      strcmp(d, "local") == 0 || strcmp(d, "broadcasthost") == 0) return;
  if (isDupe(d)) return;
  strncpy(domains[domainCount], d, MAX_DOMAIN_LEN - 1);
  domains[domainCount][MAX_DOMAIN_LEN - 1] = '\0';
  for (char* p = domains[domainCount]; *p; p++) *p = toLowerAscii(*p);
  domainLens[domainCount] = (uint8_t)strlen(domains[domainCount]);
  domainCount++;
  domainIndexDirty = true;
}

void processLine(const char* line) {
  if (line[0] == '#' || line[0] == '\0' || line[0] == '\n') return;
  if (strlen(line) > 200) return;

  const char* d = nullptr;
  if (strncmp(line, "0.0.0.0 ", 8) == 0) d = line + 8;
  else if (strncmp(line, "127.0.0.1 ", 10) == 0) d = line + 10;
  else if (!strstr(line, "://") && line[0] != '[') d = line;
  if (!d || !*d) return;

  char clean[MAX_DOMAIN_LEN];
  int i = 0;
  while (d[i] && d[i] != '/' && d[i] != ' ' && d[i] != '\t' && d[i] != '#' && i < MAX_DOMAIN_LEN - 1) {
    clean[i] = toLowerAscii(d[i]); i++;
  }
  clean[i] = '\0';
  if (strlen(clean) >= 3 && strlen(clean) < 64) addDomain(clean);
}

void fetchRemoteBlocklist() {
  if (isUpdating) return;
  isUpdating = true;

  if (WiFi.status() != WL_CONNECTED) { isUpdating = false; return; }

  Serial.println("Fetching remote blocklist...");
  // Reset to built-in domains, then add remote ones on top
  loadBuiltinDomains();

  WiFiClientSecure* client = new WiFiClientSecure;
  if (!client) { Serial.println("TLS alloc fail"); isUpdating = false; return; }
  client->setInsecure();

  HTTPClient http;
  if (!http.begin(*client, BLOCKLIST_URL)) { delete client; isUpdating = false; return; }
  http.setTimeout(60000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

  int code = http.GET();
  if (code != 200) {
    Serial.printf("HTTP %d\n", code);
    http.end(); delete client; isUpdating = false; return;
  }

  WiFiClient* stream = http.getStreamPtr();
  char lineBuf[256];
  int lineIdx2 = 0;
  char readBuf[512];
  unsigned long lastYield = millis(), startTime = millis();

  while ((http.connected() || stream->available()) && domainCount < MAX_DOMAINS && !stopUpdate) {
    int avail = stream->available();
    if (avail <= 0) {
      if (!http.connected()) break;
      delay(5);
      if (millis() - startTime > 120000) break;
      continue;
    }
    int n = stream->readBytes(readBuf, min(avail, (int)sizeof(readBuf)));
    for (int i = 0; i < n; i++) {
      char c = readBuf[i];
      if (c == '\n' || c == '\r') {
        if (lineIdx2 > 0) { lineBuf[lineIdx2] = '\0'; processLine(lineBuf); lineIdx2 = 0; }
      } else if (lineIdx2 < 255) {
        lineBuf[lineIdx2++] = c;
      }
    }
    if (millis() - lastYield > 100) { yield(); webServer.handleClient(); lastYield = millis(); }
  }
  if (lineIdx2 > 0) { lineBuf[lineIdx2] = '\0'; processLine(lineBuf); }

  http.end(); delete client;
  Serial.printf("Blocklist: %d domains loaded (%s)\n", domainCount, stopUpdate ? "stopped" : "done");
  isUpdating = false;
}

// ============================================================================
// DNS
// ============================================================================
bool isBlocked(const char* domain) {
  if (!domain || !*domain) return false;
  char low[MAX_DOMAIN_LEN];
  size_t k = 0;
  while (domain[k] && k < (MAX_DOMAIN_LEN - 1)) {
    low[k] = toLowerAscii(domain[k]);
    k++;
  }
  low[k] = '\0';
  uint8_t dlen = (uint8_t)k;

  if (binarySearchDomain(low, dlen)) return true;

  for (uint8_t i = 0; i < dlen; i++) {
    if (low[i] != '.') continue;
    const char* suffix = low + i + 1;
    uint8_t slen = (uint8_t)(dlen - i - 1);
    if (slen >= 3 && binarySearchDomain(suffix, slen)) return true;
  }
  return false;
}

bool parseDNSQuery(uint8_t* buf, int len, char* out) {
  int pos = 12, idx = 0;
  while (pos < len) {
    int ll = buf[pos];
    if (ll == 0) break;
    if (ll > 63 || pos + ll >= len) return false;
    if (idx > 0) out[idx++] = '.';
    pos++;
    for (int i = 0; i < ll && idx < MAX_DOMAIN_LEN - 1; i++) out[idx++] = buf[pos++];
  }
  out[idx] = '\0';
  return idx > 0;
}

void logQ(const char* d, bool blk) {
  strncpy(queryLog[logIdx].domain, d, MAX_DOMAIN_LEN - 1);
  queryLog[logIdx].domain[MAX_DOMAIN_LEN - 1] = '\0';
  queryLog[logIdx].blocked = blk;
  queryLog[logIdx].ts = millis();
  logIdx = (logIdx + 1) % RECENT_LOG_SIZE;
}

void sendBlocked(uint8_t* q, int qlen) {
  uint8_t r[DNS_BUF_SIZE];
  memcpy(r, q, qlen);
  r[2] = 0x81; r[3] = 0x80;
  r[6] = 0; r[7] = 1;
  int p = qlen;
  r[p++]=0xC0; r[p++]=0x0C;
  r[p++]=0; r[p++]=1;
  r[p++]=0; r[p++]=1;
  r[p++]=0; r[p++]=0; r[p++]=0; r[p++]=0x3C;
  r[p++]=0; r[p++]=4;
  r[p++]=0; r[p++]=0; r[p++]=0; r[p++]=0;
  dnsServer.beginPacket(dnsServer.remoteIP(), dnsServer.remotePort());
  dnsServer.write(r, p);
  dnsServer.endPacket();
}

void forwardDNS(uint8_t* q, int qlen) {
  WiFiUDP fwd;
  IPAddress servers[] = {dns1, dns2};
  for (int s = 0; s < 2; s++) {
    if (!fwd.begin(0)) continue;
    if (fwd.beginPacket(servers[s], 53)) {
      fwd.write(q, qlen);
      if (fwd.endPacket()) {
        unsigned long t = millis();
        while (fwd.parsePacket() <= 0 && millis() - t < 2000) delay(1);
        if (fwd.available()) {
          uint8_t r[DNS_BUF_SIZE];
          int n = fwd.read(r, DNS_BUF_SIZE);
          if (n > 0) {
            dnsServer.beginPacket(dnsServer.remoteIP(), dnsServer.remotePort());
            dnsServer.write(r, n);
            dnsServer.endPacket();
            fwd.stop(); return;
          }
        }
      }
    }
    fwd.stop();
  }
  // NXDOMAIN fallback
  uint8_t r[DNS_BUF_SIZE];
  memcpy(r, q, qlen);
  r[2] = 0x81; r[3] = 0x83;
  dnsServer.beginPacket(dnsServer.remoteIP(), dnsServer.remotePort());
  dnsServer.write(r, qlen);
  dnsServer.endPacket();
}

void handleDNS() {
  int sz = dnsServer.parsePacket();
  if (sz <= 0) return;

  uint8_t buf[DNS_BUF_SIZE];
  int n = dnsServer.read(buf, DNS_BUF_SIZE);
  if (n < 12) return;

  char domain[MAX_DOMAIN_LEN];
  if (!parseDNSQuery(buf, n, domain)) return;

  totalQueries++;
  bool blk = isBlocked(domain);
  logQ(domain, blk);

  if (blk) {
    blockedQueries++;
    Serial.printf("[BLOCK] %s\n", domain);
    sendBlocked(buf, n);
  } else {
    allowedQueries++;
    forwardDNS(buf, n);
  }
}

// ============================================================================
// WEB SERVER
// ============================================================================
void noCache() {
  webServer.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
  webServer.sendHeader("Pragma", "no-cache");
}

void setupWeb() {
  webServer.on("/", HTTP_GET, handleRoot);
  webServer.on("/api/stats", HTTP_GET, []() {
    noCache();
    char j[256];
    snprintf(j, sizeof(j), "{\"total\":%lu,\"blocked\":%lu,\"allowed\":%lu,\"domains\":%d,\"freeHeap\":%lu,\"uptime\":%lu,\"rssi\":%d,\"updating\":%s}",
      totalQueries, blockedQueries, allowedQueries, domainCount, ESP.getFreeHeap(), millis()/1000, WiFi.RSSI(), isUpdating?"true":"false");
    webServer.send(200, "application/json", j);
  });
  webServer.on("/api/recent", HTTP_GET, []() {
    noCache();
    String j = "[";
    unsigned long now = millis();
    int cnt = 0;
    for (int i = 0; i < RECENT_LOG_SIZE; i++) {
      int idx = (logIdx - 1 - i + RECENT_LOG_SIZE) % RECENT_LOG_SIZE;
      if (queryLog[idx].ts > 0 && queryLog[idx].domain[0]) {
        if (cnt > 0) j += ",";
        j += "{\"domain\":\"" + String(queryLog[idx].domain) + "\",\"blocked\":" +
             (queryLog[idx].blocked ? "true" : "false") + ",\"age\":" + String((now - queryLog[idx].ts)/1000) + "}";
        cnt++;
      }
    }
    j += "]";
    webServer.send(200, "application/json", j);
  });
  webServer.on("/api/live-blocked", HTTP_GET, []() {
    noCache();
    String j = "[";
    unsigned long now = millis();
    int cnt = 0;
    for (int i = 0; i < RECENT_LOG_SIZE && cnt < 10; i++) {
      int idx = (logIdx - 1 - i + RECENT_LOG_SIZE) % RECENT_LOG_SIZE;
      if (queryLog[idx].ts > 0 && queryLog[idx].blocked && queryLog[idx].domain[0]) {
        if (cnt > 0) j += ",";
        j += "{\"domain\":\"" + String(queryLog[idx].domain) + "\",\"ago\":" + String((now - queryLog[idx].ts)/1000) + "}";
        cnt++;
      }
    }
    j += "]";
    webServer.send(200, "application/json", j);
  });
  webServer.on("/api/blocklist", HTTP_GET, []() {
    noCache();
    String j = "[";
    int lim = min(domainCount, 50);
    for (int i = 0; i < lim; i++) { if (i) j += ","; j += "\"" + String(domains[i]) + "\""; }
    j += "]";
    webServer.send(200, "application/json", j);
  });
  webServer.on("/api/refresh", HTTP_POST, []() {
    if (isUpdating) {
      noCache(); webServer.send(200, "application/json", "{\"success\":false,\"message\":\"Already updating\"}"); return;
    }
    forceRefresh = true;
    noCache(); webServer.send(200, "application/json", "{\"success\":true,\"message\":\"Refresh started\"}");
  });
  webServer.on("/api/stop-refresh", HTTP_POST, []() {
    stopUpdate = true;
    noCache(); webServer.send(200, "application/json", "{\"success\":true,\"message\":\"Stopping\"}");
  });
  webServer.on("/api/debug", HTTP_GET, []() {
    noCache();
    char j[128];
    snprintf(j, sizeof(j), "{\"domains\":%d,\"heap\":%lu,\"updating\":%s}", domainCount, ESP.getFreeHeap(), isUpdating?"true":"false");
    webServer.send(200, "application/json", j);
  });
  webServer.onNotFound([]() { webServer.send(404, "text/plain", "404"); });
}

void handleRoot() {
  noCache();
  String h;
  h.reserve(8000);
  h = "<!DOCTYPE html><html><head><meta charset=UTF-8><meta name=viewport content='width=device-width,initial-scale=1'>";
  h += "<title>ESP32C3 AdBlock</title><style>";
  h += "*{margin:0;padding:0;box-sizing:border-box}";
  h += "body{font-family:'Segoe UI',Arial,sans-serif;background:linear-gradient(135deg,#1a1a2e,#16213e);color:#eee;min-height:100vh;padding:20px}";
  h += ".c{max-width:1400px;margin:0 auto}";
  h += "h1{font-size:2.2em;color:#4ecca3;text-align:center;margin-bottom:5px}";
  h += ".sub{color:#888;text-align:center;margin-bottom:20px}";
  h += ".g{display:grid;grid-template-columns:repeat(auto-fit,minmax(200px,1fr));gap:15px;margin-bottom:20px}";
  h += ".cd{background:rgba(255,255,255,.05);border-radius:12px;padding:20px;border:1px solid rgba(255,255,255,.1)}";
  h += ".cd h3{color:#4ecca3;margin-bottom:10px;font-size:1em}";
  h += ".st{font-size:2.2em;font-weight:bold}.st-t{color:#4ecca3}.st-b{color:#ff6b6b}.st-a{color:#51cf66}";
  h += ".sl{color:#888;font-size:.85em;margin-top:3px}";
  h += ".ib{background:rgba(78,204,163,.1);border-left:4px solid #4ecca3;padding:12px;margin-bottom:15px;border-radius:5px}";
  h += ".ib code{background:rgba(0,0,0,.3);padding:2px 6px;border-radius:3px;font-family:monospace}";
  h += ".tc{max-height:350px;overflow-y:auto}";
  h += "table{width:100%;border-collapse:collapse;margin-top:10px}";
  h += "th,td{padding:10px;text-align:left;border-bottom:1px solid rgba(255,255,255,.1)}";
  h += "th{color:#4ecca3;font-weight:600;position:sticky;top:0;background:rgba(0,0,0,.3)}";
  h += ".bk{color:#ff6b6b;font-weight:bold}.ok{color:#51cf66}";
  h += ".fl{animation:p .5s}@keyframes p{from{background:rgba(255,107,107,.3)}to{background:transparent}}";
  h += ".li{display:inline-block;width:8px;height:8px;border-radius:50%;background:#51cf66;animation:bl 1s infinite;margin-right:6px}";
  h += "@keyframes bl{0%,100%{opacity:1}50%{opacity:.3}}";
  h += "button{background:#4ecca3;color:#1a1a2e;border:none;padding:10px 20px;border-radius:8px;cursor:pointer;font-weight:bold;margin:5px}";
  h += "button:hover{background:#3db893}";
  h += ".ls{display:grid;grid-template-columns:1fr 1fr;gap:15px;margin-bottom:20px}";
  h += ".badge{display:inline-block;background:#ff6b6b;color:#fff;padding:3px 10px;border-radius:15px;font-size:.85em;font-weight:bold;margin-left:8px}";
  h += ".status{text-align:center;padding:8px;background:rgba(78,204,163,.15);border-radius:8px;margin-bottom:15px;display:none}";
  h += "@media(max-width:900px){.ls{grid-template-columns:1fr}h1{font-size:1.6em}.st{font-size:1.8em}}";
  h += "</style></head><body><div class=c>";

  // Use raw UTF-8 bytes for emoji
  h += "<h1>\xF0\x9F\x9B\xA1 ESP32C3 AdBlock <span class=li></span></h1>";
  h += "<p class=sub>DNS: <code>" + deviceIP.toString() + "</code> | " + String(domainCount) + " domains loaded</p>";
  h += "<div class=status id=st></div>";

  // Stats cards
  h += "<div class=g>";
  h += "<div class=cd><h3>Queries</h3><div class='st st-t' id=sT>" + String(totalQueries) + "</div><div class=sl>total processed</div></div>";
  h += "<div class=cd><h3>Blocked</h3><div class='st st-b' id=sB>" + String(blockedQueries) + "</div><div class=sl>ads stopped</div></div>";
  h += "<div class=cd><h3>Allowed</h3><div class='st st-a' id=sA>" + String(allowedQueries) + "</div><div class=sl>legit queries</div></div>";
  h += "<div class=cd><h3>Domains</h3><div class=st id=sD>" + String(domainCount) + "</div><div class=sl>in blocklist</div></div>";
  h += "</div>";

  // Info bar
  float rate = totalQueries > 0 ? (float)blockedQueries / totalQueries * 100.0f : 0;
  h += "<div class=ib><b>Block Rate:</b> <span id=bR>" + String(rate, 1) + "</span>%";
  h += " | <b>WiFi:</b> <span id=wS>" + String(WiFi.RSSI()) + "</span>dBm";
  h += " | <b>Heap:</b> <span id=hP>" + String(ESP.getFreeHeap()/1024) + "</span>KB";
  h += " | <b>Up:</b> <span id=uT>-</span></div>";

  // Tables
  h += "<div class=ls>";
  h += "<div class=cd><h3>\xF0\x9F\x94\xA5 Blocked <span class=badge id=bB>0</span></h3><div class=tc><table><thead><tr><th>Domain</th><th>Ago</th></tr></thead><tbody id=bT></tbody></table></div></div>";
  h += "<div class=cd><h3>\xF0\x9F\x93\x8B All Requests</h3><div class=tc><table><thead><tr><th>Domain</th><th>Status</th><th>Ago</th></tr></thead><tbody id=rT></tbody></table></div></div>";
  h += "</div>";

  // Buttons
  h += "<div style=text-align:center>";
  h += "<button onclick=doRefresh() id=rBtn>\xF0\x9F\x94\x84 Refresh Blocklist</button>";
  h += "<button onclick=doStop() id=sBtn style='background:#ff6b6b;display:none'>\xE2\x9B\x94 Stop</button>";
  h += "</div>";

  // JS
  h += "<script>";
  h += "function X(u,cb){var x=new XMLHttpRequest;x.open('GET',u+'?_='+Date.now(),!0);x.timeout=4000;x.onload=function(){if(x.status==200)try{cb(JSON.parse(x.responseText))}catch(e){}};x.send()}";
  h += "function uS(){X('/api/stats',function(s){";
  h += "document.getElementById('sT').textContent=s.total;";
  h += "document.getElementById('sB').textContent=s.blocked;";
  h += "document.getElementById('sA').textContent=s.allowed;";
  h += "document.getElementById('sD').textContent=s.domains;";
  h += "document.getElementById('bR').textContent=s.total>0?((s.blocked/s.total)*100).toFixed(1):'0.0';";
  h += "document.getElementById('wS').textContent=s.rssi;";
  h += "document.getElementById('hP').textContent=Math.floor(s.freeHeap/1024);";
  h += "var u=s.uptime,d=Math.floor(u/86400),hr=Math.floor(u%86400/3600),m=Math.floor(u%3600/60);";
  h += "document.getElementById('uT').textContent=d+'d '+hr+'h '+m+'m';";
  h += "if(s.updating){document.getElementById('sBtn').style.display='inline';document.getElementById('st').style.display='block';document.getElementById('st').textContent='Updating blocklist... '+s.domains+' domains so far'}";
  h += "else{document.getElementById('sBtn').style.display='none';document.getElementById('st').style.display='none'}";
  h += "})}";
  h += "function uB(){X('/api/live-blocked',function(b){var t=document.getElementById('bT'),s='',c=0;";
  h += "b.forEach(function(i){s+='<tr class=fl><td><b>'+i.domain+'</b></td><td>'+i.ago+'s</td></tr>';c++});";
  h += "t.innerHTML=s;document.getElementById('bB').textContent=c})}";
  h += "function uR(){X('/api/recent',function(r){var t=document.getElementById('rT'),s='';";
  h += "if(!r.length)s='<tr><td colspan=3 style=text-align:center;color:#888>Waiting...</td></tr>';";
  h += "else r.forEach(function(i){s+='<tr><td>'+i.domain+'</td><td class='+(i.blocked?'bk>BLOCKED':'ok>OK')+'</td><td>'+i.age+'s</td></tr>'});";
  h += "t.innerHTML=s})}";
  h += "function doRefresh(){var x=new XMLHttpRequest;x.open('POST','/api/refresh',!0);x.timeout=5000;";
  h += "x.onload=function(){document.getElementById('sBtn').style.display='inline';document.getElementById('st').style.display='block';document.getElementById('st').textContent='Refreshing...'};x.send()}";
  h += "function doStop(){var x=new XMLHttpRequest;x.open('POST','/api/stop-refresh',!0);x.timeout=3000;x.onload=function(){document.getElementById('sBtn').style.display='none'};x.send()}";
  h += "function tick(){uS();setTimeout(uR,300);setTimeout(uB,600)}";
  h += "tick();setInterval(tick,3000);";
  h += "</script>";

  h += "<div style='text-align:center;margin-top:30px;color:#555;font-size:.8em'>ESP32C3 AdBlock | " + String(ESP.getFreeHeap()/1024) + "KB free</div>";
  h += "</div></body></html>";
  webServer.send(200, "text/html", h);
}