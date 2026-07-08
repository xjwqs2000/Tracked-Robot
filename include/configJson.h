#ifndef CONFIG_JSON_H
#define CONFIG_JSON_H

#include <Arduino.h>

// 1. 定义系统配置参数结构体
struct RobotConfig {
    float speed;         // 标定速度 (cm/s)
    int pwm;             // 标定PWM值
    char wifi_ssid[32];  // Wi-Fi 热点名称
};

// 2. 声明配置管理类 (更名为 ConfigJson)
class ConfigJson {
private:
    const char* _filePath;
    
    // 默认出厂参数
    const float _defaultSpeed = 3.30;
    const int _defaultPwm = 180;
    const char* _defaultSsid = "Robot-JJ";

public:
    RobotConfig data; // 暴露在外的全局配置数据

    // 构造函数
    ConfigJson(const char* filePath = "/config.json");

    // 核心操作方法
    bool begin();       // 初始化系统并读取
    bool load();        // 仅从 Flash 读取
    bool save();        // 写入 Flash 永久保存
    void setDefaults(); // 恢复出厂设置
};

// 3. 声明一个全局外部变量 (更名为 configMgrJson)
extern ConfigJson configMgrJson;

#endif // CONFIG_JSON_H