/***************************************************************************
 * Messages about the iPair
 *
 * Made by tools of the iPair plugin (mklang.py), do not edit.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This software is distributed on an "AS IS" basis, WITHOUT WARRANTY OF ANY
 * KIND, either express or implied.
 *
 ****************************************************************************/
enum {
    MSG_CONNECTED,
    MSG_DISCONNECTED,
    MSG_UNPLUGGED,
    MSG_PLUGGED,
    MSG_COUNT
};

/* The first one is for all other languages */
static const struct {
    const char *file;
    const char *text[MSG_COUNT];
} messages[] = {
    { "english", {
        "Connected",
        "Disconnected",
        "iPair unplugged",
        "iPair plugged in",
    } },
    { "vietnamese", {
        "Đã kết nối",
        "Đã ngắt kết nối",
        "Đã rút iPair",
        "Đã cắm iPair",
    } },
    { "deutsch", {
        "Verbunden",
        "Getrennt",
        "iPair entfernt",
        "iPair eingesteckt",
    } },
    { "francais", {
        "Connecté",
        "Déconnecté",
        "iPair débranché",
        "iPair branché",
    } },
    { "espanol", {
        "Conectado",
        "Desconectado",
        "iPair desenchufado",
        "iPair enchufado",
    } },
    { "italiano", {
        "Connesso",
        "Disconnesso",
        "iPair scollegato",
        "iPair collegato",
    } },
    { "portugues", {
        "Conectado",
        "Desconectado",
        "iPair removido",
        "iPair conectado",
    } },
    { "portugues-brasileiro", {
        "Conectado",
        "Desconectado",
        "iPair removido",
        "iPair conectado",
    } },
    { "nederlands", {
        "Verbonden",
        "Verbinding verbroken",
        "iPair losgekoppeld",
        "iPair aangesloten",
    } },
    { "vlaams", {
        "Verbonden",
        "Verbinding verbroken",
        "iPair losgekoppeld",
        "iPair aangesloten",
    } },
    { "polski", {
        "Połączono",
        "Rozłączono",
        "iPair odłączony",
        "iPair podłączony",
    } },
    { "czech", {
        "Připojeno",
        "Odpojeno",
        "iPair odpojen",
        "iPair připojen",
    } },
    { "svenska", {
        "Ansluten",
        "Frånkopplad",
        "iPair urkopplad",
        "iPair inkopplad",
    } },
    { "turkce", {
        "Bağlandı",
        "Bağlantı kesildi",
        "iPair çıkarıldı",
        "iPair takıldı",
    } },
    { "russian", {
        "Подключено",
        "Отключено",
        "iPair отсоединён",
        "iPair подключён",
    } },
    { "ukrainian", {
        "Підключено",
        "Відключено",
        "iPair від'єднано",
        "iPair під'єднано",
    } },
    { "japanese", {
        "接続しました",
        "切断しました",
        "iPairが外されました",
        "iPairが接続されました",
    } },
    { "korean", {
        "연결됨",
        "연결 끊김",
        "iPair 분리됨",
        "iPair 연결됨",
    } },
    { "chinese-simp", {
        "已连接",
        "已断开连接",
        "iPair 已拔出",
        "iPair 已插入",
    } },
    { "chinese-trad", {
        "已連線",
        "已中斷連線",
        "iPair 已拔出",
        "iPair 已插入",
    } },
};
