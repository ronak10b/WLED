/*
 * ArtPollReply Usermod for WLED
 * ==============================
 * Keeps WLED permanently visible as an Art-Net node in DMX controllers
 * such as ChamSys MagicQ, MA2, and others.
 *
 * INSTALLATION:
 *   1. Copy this file to:  wled00/usermods/artpoll_reply_usermod.h
 *   2. In wled00/usermods.h  add:
 *        #include "usermods/artpoll_reply_usermod.h"
 *   3. In wled00/usermods.h  inside registerUsermods() add:
 *        usermods.add(new ArtPollReplyUsermod());
 *   4. Flash WLED as normal.
 *
 * WHAT IT DOES:
 *   - Broadcasts ArtPollReply every 2.5s (Art-Net spec keep-alive interval)
 *   - Responds to incoming ArtPoll requests immediately
 *   - Reads universe/port settings live from WLED's own config (e131Port etc.)
 *   - Shows in MagicQ Setup → DMX I/O as a permanent output node
 *
 * NO CORE WLED CHANGES REQUIRED.
 */

#pragma once

#include "wled.h"
#include <WiFiUdp.h>

#ifndef ARTPOLL_KEEPALIVE_MS
  #define ARTPOLL_KEEPALIVE_MS 2500   // Art-Net spec: reply every 2.5s
#endif

class ArtPollReplyUsermod : public Usermod {
private:
  WiFiUDP   _udp;
  WiFiUDP   _sendUdp;
  bool      _udpStarted    = false;
  uint32_t  _lastReply     = 0;
  uint32_t  _replySentCount = 0;
  uint32_t  _pollRxCount   = 0;

  static const uint16_t ARTNET_PORT = 6454;

  // -------------------------------------------------------------------------
  // Build and broadcast ArtPollReply
  // -------------------------------------------------------------------------
  void sendArtPollReply()
  {
    if (WiFi.status() != WL_CONNECTED) return;

    IPAddress localIP    = WiFi.localIP();
    IPAddress subnetMask = WiFi.subnetMask();
    IPAddress gateway    = WiFi.gatewayIP();
    IPAddress broadcast  = (~subnetMask) | gateway;

    uint8_t packet[239];
    memset(packet, 0, sizeof(packet));

    // --- Art-Net Header ---
    memcpy(packet, "Art-Net\0", 8);           // ID
    packet[8]  = 0x00;                        // OpPollReply lo
    packet[9]  = 0x21;                        // OpPollReply hi

    // --- IP & Port ---
    packet[10] = localIP[0];
    packet[11] = localIP[1];
    packet[12] = localIP[2];
    packet[13] = localIP[3];
    packet[14] = 0x36;                        // Port 6454 lo
    packet[15] = 0x19;                        // Port 6454 hi

    // --- Version ---
    packet[16] = 0x00;
    packet[17] = 0x01;

    // --- Net / Sub switch ---
    // WLED stores Art-Net universe in e131Universe (0-based)
    uint8_t artUniverse = (uint8_t)(e131Universe & 0x0F);
    uint8_t artSubnet   = (uint8_t)((e131Universe >> 4) & 0x0F);
    uint8_t artNet      = (uint8_t)((e131Universe >> 8) & 0x7F);

    packet[18] = artNet;                      // NetSwitch
    packet[19] = artSubnet;                   // SubSwitch

    // --- OEM / Status ---
    packet[20] = 0xFF;                        // OEM hi (unknown/generic)
    packet[21] = 0x00;                        // OEM lo
    packet[22] = 0x00;                        // UBEA version
    packet[23] = 0b00100000;                  // Status1: DHCP capable

    // --- ESTA manufacturer (0x0000 = not registered) ---
    packet[24] = 0x00;
    packet[25] = 0x00;

    // --- Short name (18 bytes) ---
    char shortName[18];
    snprintf(shortName, sizeof(shortName), "WLED-%s", serverDescription);
    memcpy(&packet[26], shortName, min((int)strlen(shortName), 17));

    // --- Long name (64 bytes) ---
    char longName[64];
    snprintf(longName, sizeof(longName), "WLED Art-Net Node | IP:%s | Univ:%d",
             localIP.toString().c_str(), e131Universe);
    memcpy(&packet[44], longName, min((int)strlen(longName), 63));

    // --- Node report (64 bytes) ---
    char report[64];
    snprintf(report, sizeof(report), "#0001 [%lu] OK Polls:%lu",
             _replySentCount, _pollRxCount);
    memcpy(&packet[108], report, min((int)strlen(report), 63));

    // --- Port counts ---
    packet[172] = 0x00;
    packet[173] = 0x01;                       // 1 port

    // --- Port types: 0x80 = DMX512 output ---
    packet[174] = 0x80;

    // --- GoodOutput: bit7 = data being transmitted ---
    packet[182] = 0x80;

    // --- SwOut: output universe (low nibble) ---
    packet[190] = artUniverse;

    // --- Style: 0x00 = Node ---
    packet[200] = 0x00;

    // --- MAC address ---
    uint8_t mac[6];
    WiFi.macAddress(mac);
    memcpy(&packet[201], mac, 6);

    // --- BindIP ---
    packet[207] = localIP[0];
    packet[208] = localIP[1];
    packet[209] = localIP[2];
    packet[210] = localIP[3];

    // --- BindIndex ---
    packet[211] = 0x01;

    // --- Status2: DHCP + 15-bit port addr support ---
    packet[212] = 0x0E;

    // --- Broadcast the reply ---
    _sendUdp.beginPacket(broadcast, ARTNET_PORT);
    _sendUdp.write(packet, sizeof(packet));
    _sendUdp.endPacket();

    _replySentCount++;
    _lastReply = millis();

    DEBUG_PRINTF("[ArtPoll] Reply #%lu sent → %s | Universe=%d\n",
                 _replySentCount, broadcast.toString().c_str(), e131Universe);
  }

  // -------------------------------------------------------------------------
  // Check for incoming ArtPoll packets and respond
  // -------------------------------------------------------------------------
  void handleIncoming()
  {
    int pktSize = _udp.parsePacket();
    if (pktSize <= 0) return;

    uint8_t buf[20];
    int bytesRead = _udp.read(buf, sizeof(buf));

    if (bytesRead < 10) return;
    if (memcmp(buf, "Art-Net\0", 8) != 0) return;

    uint16_t opcode = buf[8] | (buf[9] << 8);

    if (opcode == 0x2000) {                   // ArtPoll
      _pollRxCount++;
      DEBUG_PRINTF("[ArtPoll] <<< ArtPoll received from %s (count=%lu)\n",
                   _udp.remoteIP().toString().c_str(), _pollRxCount);
      sendArtPollReply();
    }
  }

public:
  // -------------------------------------------------------------------------
  // Usermod interface
  // -------------------------------------------------------------------------
  void setup() override
  {
    if (!_udpStarted) {
      _udpStarted = _udp.begin(ARTNET_PORT);
      _sendUdp.begin(6456);                   // ephemeral send socket
      DEBUG_PRINTF("[ArtPoll] UDP listener %s on port %d\n",
                   _udpStarted ? "started" : "FAILED", ARTNET_PORT);
    }
  }

  void loop() override
  {
    if (WiFi.status() != WL_CONNECTED) return;
    if (!_udpStarted) { setup(); return; }

    // Respond to any incoming ArtPoll
    handleIncoming();

    // Keep-alive broadcast every 2.5s (Art-Net spec requirement)
    if (millis() - _lastReply >= ARTPOLL_KEEPALIVE_MS) {
      sendArtPollReply();
    }
  }

  // Called by WLED after WiFi connects (re-init UDP if needed)
  void onStateChange(uint8_t callMode) override
  {
    if (callMode == CALL_MODE_INIT) {
      _udpStarted = false;
      setup();
      // Double-announce on connect so console catches it quickly
      sendArtPollReply();
      delay(150);
      sendArtPollReply();
    }
  }

  uint16_t getId() override { return USERMOD_ID_UNSPECIFIED; }

  // Optional: expose status to WLED JSON info endpoint
  void addToJsonInfo(JsonObject& root) override
  {
    JsonObject user = root["u"];
    if (user.isNull()) user = root.createNestedObject("u");
    JsonArray  arr  = user.createNestedArray("ArtPoll");
    arr.add(_replySentCount);
    arr.add(" replies sent");
  }
};
