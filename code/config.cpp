#include "config.h"
#include "web_handlers.h"

// 保存配置到NVS
void saveConfig() {
  preferences.begin("sms_config", false);
  preferences.putString("smtpServer", config.smtpServer);
  preferences.putInt("smtpPort", config.smtpPort);
  preferences.putString("smtpUser", config.smtpUser);
  preferences.putString("smtpPass", config.smtpPass);
  preferences.putString("smtpSendTo", config.smtpSendTo);
  preferences.putString("adminPhone", config.adminPhone);
  preferences.putString("webUser", config.webUser);
  preferences.putString("webPass", config.webPass);
  preferences.putString("numBlkList", config.numberBlackList);
  preferences.putString("notifyIcon", config.notificationIcon);
  preferences.putString("cellularApnName", config.cellularApnName);
  preferences.putString("cellularApn", config.cellularApn);
  preferences.putString("cellularApnUser", config.cellularApnUser);
  preferences.putString("cellularApnPass", config.cellularApnPass);
  for (int i = 0; i < MAX_CELLULAR_APN_PROFILES; i++) {
    String prefix = "apn" + String(i);
    preferences.putString((prefix + "Name").c_str(), config.cellularApnProfiles[i].name);
    preferences.putString((prefix + "Iccid").c_str(), config.cellularApnProfiles[i].iccid);
    preferences.putString((prefix + "Imsi").c_str(), config.cellularApnProfiles[i].imsi);
    preferences.putString((prefix + "Value").c_str(), config.cellularApnProfiles[i].apn);
    preferences.putString((prefix + "User").c_str(), config.cellularApnProfiles[i].user);
    preferences.putString((prefix + "Pass").c_str(), config.cellularApnProfiles[i].pass);
  }
  
  // 保存推送通道配置
  for (int i = 0; i < MAX_PUSH_CHANNELS; i++) {
    String prefix = "push" + String(i);
    preferences.putBool((prefix + "en").c_str(), config.pushChannels[i].enabled);
    preferences.putUChar((prefix + "type").c_str(), (uint8_t)config.pushChannels[i].type);
    preferences.putString((prefix + "url").c_str(), config.pushChannels[i].url);
    preferences.putString((prefix + "name").c_str(), config.pushChannels[i].name);
    preferences.putString((prefix + "k1").c_str(), config.pushChannels[i].key1);
    preferences.putString((prefix + "k2").c_str(), config.pushChannels[i].key2);
    preferences.putString((prefix + "body").c_str(), config.pushChannels[i].customBody);
  }
  
  preferences.end();
  logCaptureLn(String("配置已保存"));
}

// 从NVS加载配置
void loadConfig() {
  preferences.begin("sms_config", true);
  config.smtpServer = preferences.getString("smtpServer", "");
  config.smtpPort = preferences.getInt("smtpPort", 465);
  config.smtpUser = preferences.getString("smtpUser", "");
  config.smtpPass = preferences.getString("smtpPass", "");
  config.smtpSendTo = preferences.getString("smtpSendTo", "");
  config.adminPhone = preferences.getString("adminPhone", "");
  config.webUser = preferences.getString("webUser", DEFAULT_WEB_USER);
  config.webPass = preferences.getString("webPass", DEFAULT_WEB_PASS);
  config.numberBlackList = preferences.getString("numBlkList", "");
  config.notificationIcon = preferences.getString("notifyIcon", "📱");
  if (config.notificationIcon.length() == 0) config.notificationIcon = "📱";
  config.cellularApnName = preferences.getString("cellularApnName", "");
  config.cellularApn = preferences.getString("cellularApn", "");
  config.cellularApnUser = preferences.getString("cellularApnUser", "");
  config.cellularApnPass = preferences.getString("cellularApnPass", "");
  for (int i = 0; i < MAX_CELLULAR_APN_PROFILES; i++) {
    String prefix = "apn" + String(i);
    config.cellularApnProfiles[i].name = preferences.getString((prefix + "Name").c_str(), "");
    config.cellularApnProfiles[i].iccid = preferences.getString((prefix + "Iccid").c_str(), "");
    config.cellularApnProfiles[i].imsi = preferences.getString((prefix + "Imsi").c_str(), "");
    config.cellularApnProfiles[i].apn = preferences.getString((prefix + "Value").c_str(), "");
    config.cellularApnProfiles[i].user = preferences.getString((prefix + "User").c_str(), "");
    config.cellularApnProfiles[i].pass = preferences.getString((prefix + "Pass").c_str(), "");
  }
  
  // 加载推送通道配置
  for (int i = 0; i < MAX_PUSH_CHANNELS; i++) {
    String prefix = "push" + String(i);
    config.pushChannels[i].enabled = preferences.getBool((prefix + "en").c_str(), false);
    config.pushChannels[i].type = (PushType)preferences.getUChar((prefix + "type").c_str(), PUSH_TYPE_POST_JSON);
    config.pushChannels[i].url = preferences.getString((prefix + "url").c_str(), "");
    config.pushChannels[i].name = preferences.getString((prefix + "name").c_str(), "通道" + String(i + 1));
    config.pushChannels[i].key1 = preferences.getString((prefix + "k1").c_str(), "");
    config.pushChannels[i].key2 = preferences.getString((prefix + "k2").c_str(), "");
    config.pushChannels[i].customBody = preferences.getString((prefix + "body").c_str(), "");
  }
  
  // 兼容旧配置：如果有旧的httpUrl配置，迁移到第一个通道
  String oldHttpUrl = preferences.getString("httpUrl", "");
  if (oldHttpUrl.length() > 0 && !config.pushChannels[0].enabled) {
    config.pushChannels[0].enabled = true;
    config.pushChannels[0].url = oldHttpUrl;
    config.pushChannels[0].type = preferences.getUChar("barkMode", 0) != 0 ? PUSH_TYPE_BARK : PUSH_TYPE_POST_JSON;
    config.pushChannels[0].name = "迁移通道";
    logCaptureLn(String("已迁移旧HTTP配置到推送通道1"));
  }
  
  preferences.end();
  logCaptureLn(String("配置已加载"));
}

const CellularApnProfile* findCellularApnProfile(const String& iccid,
                                                  const String& imsi) {
  // ICCID 可用时优先精确匹配，避免同一 IMSI 的旧配置误套用到另一张卡。
  if (iccid.length() > 0) {
    for (int i = 0; i < MAX_CELLULAR_APN_PROFILES; i++) {
      const CellularApnProfile& profile = config.cellularApnProfiles[i];
      if (profile.iccid.length() > 0 && profile.iccid == iccid) return &profile;
    }
    return nullptr;
  }

  // 模组读不到 ICCID 时，允许配置中的 IMSI 生效。
  if (imsi.length() > 0) {
    for (int i = 0; i < MAX_CELLULAR_APN_PROFILES; i++) {
      const CellularApnProfile& profile = config.cellularApnProfiles[i];
      if (profile.imsi.length() > 0 && profile.imsi == imsi) return &profile;
    }
  }
  return nullptr;
}

// 检查推送通道是否有效配置
bool isPushChannelValid(const PushChannel& ch) {
  if (!ch.enabled) return false;
  
  switch (ch.type) {
    case PUSH_TYPE_POST_JSON:
    case PUSH_TYPE_BARK:
    case PUSH_TYPE_GET:
    case PUSH_TYPE_DINGTALK:
    case PUSH_TYPE_FEISHU:
    case PUSH_TYPE_CUSTOM:
      return ch.url.length() > 0;
    case PUSH_TYPE_PUSHPLUS:
    case PUSH_TYPE_SERVERCHAN:
      return ch.key1.length() > 0;  // 这两个主要靠key1（token/sendkey）
    case PUSH_TYPE_GOTIFY:
      return ch.url.length() > 0 && ch.key1.length() > 0;  // 需要URL和Token
    case PUSH_TYPE_TELEGRAM:
      return ch.key1.length() > 0 && ch.key2.length() > 0; // 需要Chat ID和Token
    default:
      return false;
  }
}

// 检查配置是否有效（至少配置了邮件或任一推送通道）
bool isConfigValid() {
  bool emailValid = config.smtpServer.length() > 0 && 
                    config.smtpUser.length() > 0 && 
                    config.smtpPass.length() > 0 && 
                    config.smtpSendTo.length() > 0;
  
  bool pushValid = false;
  for (int i = 0; i < MAX_PUSH_CHANNELS; i++) {
    if (isPushChannelValid(config.pushChannels[i])) {
      pushValid = true;
      break;
    }
  }
  
  return emailValid || pushValid;
}

// 获取当前设备URL
String getDeviceUrl() {
  return "http://" + WiFi.localIP().toString() + "/";
}
