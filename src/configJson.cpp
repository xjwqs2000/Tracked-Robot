#include "configJson.h"
#include <LittleFS.h>
#include <ArduinoJson.h>

// 实例化全局配置管理器对象
ConfigJson configMgrJson("/config.json");

// 构造函数
ConfigJson::ConfigJson(const char* filePath) {
    _filePath = filePath;
}

// 初始化并加载
bool ConfigJson::begin() {
    if (!LittleFS.begin(true)) {
        Serial.println("[ConfigJson] 严重错误: LittleFS 挂载失败！");
        return false;
    }
    return load();
}

// 从 Flash 加载配置文件
bool ConfigJson::load() {
    File configFile = LittleFS.open(_filePath, "r");
    
    if (!configFile) {
        Serial.println("[ConfigJson] 未找到配置文件，正在生成出厂默认配置...");
        setDefaults();
        return save(); 
    }

    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, configFile);
    configFile.close();

    if (error) {
        Serial.print("[ConfigJson] JSON 解析失败: ");
        Serial.println(error.c_str());
        Serial.println("[ConfigJson] 正在恢复默认设置...");
        setDefaults();
        return save();
    }

    // 将 JSON 数据解析到结构体中
    data.speed = doc["speed"] | _defaultSpeed;
    data.pwm = doc["pwm"] | _defaultPwm;
    strlcpy(data.wifi_ssid, doc["wifi_ssid"] | _defaultSsid, sizeof(data.wifi_ssid));

    Serial.println("[ConfigJson] === 当前系统配置 ===");
    Serial.printf(" - 速度标定: %.2f cm/s\n", data.speed);
    Serial.printf(" - 标定 PWM : %d\n", data.pwm);
    Serial.printf(" - 热点名称: %s\n", data.wifi_ssid);
    Serial.println("===============================");
    
    return true;
}

// 将内存中的配置固化到 Flash
bool ConfigJson::save() {
    File configFile = LittleFS.open(_filePath, "w");
    if (!configFile) {
        Serial.println("[ConfigJson] 错误: 无法打开文件进行写入！");
        return false;
    }

    JsonDocument doc;
    
    doc["speed"] = data.speed;
    doc["pwm"] = data.pwm;
    doc["wifi_ssid"] = data.wifi_ssid;

    if (serializeJson(doc, configFile) == 0) {
        Serial.println("[ConfigJson] 错误: 序列化写入失败！");
        configFile.close();
        return false;
    }

    configFile.close();
    Serial.println("[ConfigJson] [+] 配置参数已成功固化到 Flash。");
    return true;
}

// 恢复出厂设置辅助函数
void ConfigJson::setDefaults() {
    data.speed = _defaultSpeed;
    data.pwm = _defaultPwm;
    strlcpy(data.wifi_ssid, _defaultSsid, sizeof(data.wifi_ssid));
}