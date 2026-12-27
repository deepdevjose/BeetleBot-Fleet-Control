#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/fleet/ProvisionedConfig.h"
#pragma once
// PRIVATE generated file. Do not publish.
#include <stdint.h>
namespace provision {
constexpr char SSID[] = "BeetleBot-Fleet";
constexpr bool OpenAccessPoint = true;
constexpr char WifiPassword[] = "";
constexpr uint8_t Channel = 6;
constexpr uint32_t KdfIterations = 1000;
struct Account { const char* name; const char* salt; const char* hash; };
constexpr Account Accounts[1] = {
  {"admin","95a4b3c5212cd4641de12fb70cb829d3","06d4123bccf9b2ae9333c67a385bf63868e76cecaec178930507400c0e5d25b5"},
};
struct RobotProfile { const char* key; const char* profile; const char* mac; };
constexpr RobotProfile Robots[4] = {
  {"36bed4d1e4a0759728379b6f17a86e2884d5d2a4a06a4dfc320df848b2131e20","KS5002-v1",""},
  {"9a6edc45e8e61025c04fa4515697c18e6e761ddca27fd7bd1b4e340dd9aa32a3","KE3059-v1",""},
  {"b5fcc66ab8e511562375142c362ddf438d05de3fb28a7984dd468bd777deaccb","KE3059-v1",""},
  {"fb31719bbff7e59e1d7b0e99947033eb4aed3e7b16af5b2e2185c911dad85df4","KS5002-v1",""},
};
}
