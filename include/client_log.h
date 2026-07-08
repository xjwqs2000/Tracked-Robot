#pragma once

/**
 * @file client_log.h
 * @brief WiFi 客户端连接与网页访问日志接口。
 */

#include <Arduino.h>
#include <WebServer.h>
#include <HTTP_Method.h>

/**
 * @brief 注册 WiFi 事件回调，用于记录客户端连入/断开。
 * @param 无
 * @return 无
 */
void clientLogInit();

/**
 * @brief 轮询处理延迟的 AP 客户端 IP 日志（非阻塞，需在 loop 中调用）。
 * @param 无
 * @return 无
 */
void clientLogPoll();

/**
 * @brief 记录打开标定页时的客户端信息与完整 User-Agent 解析。
 * @param server 当前 HTTP 请求对应的 WebServer 实例
 * @return 无（日志输出至 Serial）
 */
void clientLogPageOpen(WebServer& server);
