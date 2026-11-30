// SPDX-FileCopyrightText: 2022-2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @copyright 2020-2020 Uniontech Technology Co., Ltd.
 *
 * @file clipboardtimer.h
 *
 * @brief 剪切板托管类
 *
 * @date 2020-06-09 10:51
 *
 * Author: bulongwei  <bulongwei@uniontech.com>
 *
 * Maintainer: bulongwei  <bulongwei@uniontech.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "clipboardtimer.h"
#include <QClipboard>
#include <QtDebug>
#include <QFile>
#include <QMimeData>
#include <QStandardPaths>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QFileInfo>
#include <QDir>
#include <QSet>
#include <cstdio>
#include "func.h"
#include "config.h"

ClipboardTimer::ClipboardTimer(QObject *parent)
    : QObject(parent)
{
    auto e = QProcessEnvironment::systemEnvironment();
    m_sessionType = e.value(QStringLiteral("XDG_SESSION_TYPE"));

    m_clipboard = QApplication::clipboard(); //获取当前剪切板
    connect(m_clipboard, &QClipboard::dataChanged, this, &ClipboardTimer::getDataChanged);
}

ClipboardTimer::~ClipboardTimer()
{
}

void ClipboardTimer::checkClipboardHasUrl()
{
    getDataChanged();
}

void ClipboardTimer::getDataChanged()
{
    static bool isInitWayland = true;

    const QMimeData *mimeData = m_clipboard->mimeData();
    QByteArray isDeepinCilpboard = mimeData->data("FROM_DEEPIN_CLIPBOARD_MANAGER");
    if(m_sessionType == QLatin1String("wayland")){
        if(m_clipboard->text() == m_lastUrl || m_clipboard->text().isEmpty()){
            return;
        }
        if(isInitWayland){
            if(!Settings::getInstance()->getIsClipboradStart(m_clipboard->text())){
                return;
            }
        }
        m_lastUrl = m_clipboard->text();
    }else {
        if (mimeData->data("TIMESTAMP") == m_timeStamp || isDeepinCilpboard == "1") {
            return;
        }
        m_timeStamp = mimeData->data("TIMESTAMP");
    }
    if (m_clipboard->ownsClipboard()) {
        return;
    }

    for (int i = 0; i < mimeData->formats().size(); i++) {
        QString format = mimeData->formats()[i];
        QString formatData = mimeData->data(mimeData->formats()[i]);
        if (format == "FROM_DEEPIN_CLIPBOARD_MANAGER") {
            return;
        }
    }

    QStringList urlList = m_clipboard->text().split("\n");
    for (int i = 0; i < urlList.size(); i++) {
        urlList[i] = urlList[i].simplified();
    }
    QString url;
    Settings *setting = Settings::getInstance();
    bool bIsHttp = setting->getHttpDownloadState();
    bool bIsMagnet = setting->getMagneticDownloadState();
    bool bIsBt = setting->getBtDownloadState();
    bool bIsMl = setting->getMLDownloadState();
    //将不符合规则链接剔除
    for (int i = 0; i < urlList.size(); i++) {
        if ((isMagnetFormat(urlList[i]) && bIsMagnet) || (isHttpFormat(urlList[i]) && bIsHttp)
                || (isBtFormat(urlList[i]) && bIsBt) || (isMlFormat(urlList[i]) && bIsMl)) {
            url.append(urlList[i]).append("\n");
        }
    }
    //将符合规则链接发送至主页面
    if (!url.isEmpty()) {
        emit sendClipboardTextChange(url);
    }
}

bool ClipboardTimer::isMagnetFormat(QString url)
{
    url = url.toLower();
    return url.mid(0, 20) == "magnet:?xt=urn:btih:";
}

bool ClipboardTimer::isHttpFormat(QString url)
{
    if ((-1 == url.indexOf("ftp:")) && (-1 == url.indexOf("http://")) && (-1 == url.indexOf("https://"))) {
        return false;
    }

    if(!isWebFormat(url)){
        return false;
    }
    QStringList list = url.split(".");
    QString suffix = list[list.size() - 1];
    QStringList typeList = getTypeList();
    if (typeList.contains(suffix)) {
        return true;
    }
    for (int i = 0; i < typeList.size(); i++) {
        if (typeList[i].toUpper() == suffix.toUpper()) {
            return true;
        }
    }

    return false;
}

bool ClipboardTimer::isBtFormat(QString url)
{
    if ((-1 == url.indexOf("ftp:")) && (-1 == url.indexOf("http://")) && (-1 == url.indexOf("https://"))) {
        return false;
    }
    if(!isWebFormat(url)){
        return false;
    }
    QStringList list = url.split(".");
    QString suffix = list[list.size() - 1];
    QStringList type;
    type << "torrent";
    if (type.contains(suffix)) {
        return true;
    }
    for (int i = 0; i < type.size(); i++) {
        if (type[i].toUpper() == suffix.toUpper()) {
            return true;
        }
    }
    return false;
}

bool ClipboardTimer::isMlFormat(QString url)
{
    if ((-1 == url.indexOf("ftp:")) && (-1 == url.indexOf("http://")) && (-1 == url.indexOf("https://"))) {
        return false;
    }
    if(!isWebFormat(url)){
        return false;
    }
    QStringList list = url.split(".");
    QString suffix = list[list.size() - 1];
    QStringList type;
    type << "metalink";
    if (type.contains(suffix)) {
        return true;
    }
    for (int i = 0; i < type.size(); i++) {
        if (type[i].toUpper() == suffix.toUpper()) {
            return true;
        }
    }
    return false;
}

void ClipboardTimer::ensureDefaultConfig(const QString &configPath)
{
    QFileInfo fileInfo(configPath);
    if (!fileInfo.exists() || fileInfo.size() == 0) {
        static bool s_defaultCopyAttempted = false;
        if (!s_defaultCopyAttempted) {
            s_defaultCopyAttempted = true;
            if (!QDir().mkpath(fileInfo.absolutePath())) {
                qWarning() << "Failed to create config directory:" << fileInfo.absolutePath();
            }
            if (QFile::exists(configPath))
                QFile::remove(configPath);
            if (!QFile::copy(CONTENT_HTTP_ADVANCED_PATH, configPath)) {
                qWarning() << "Failed to copy default config from" << CONTENT_HTTP_ADVANCED_PATH
                           << "to" << configPath;
            }
        }
    }
}

bool ClipboardTimer::migrateHttpAdvancedConfig(const QString &configPath, bool *ok)
{
    if (ok) *ok = true;
    QFile file(configPath);
    if (!file.open(QIODevice::ReadOnly)) {
        if (ok) *ok = false;
        return false;
    }
    QJsonObject obj = QJsonDocument::fromJson(file.readAll()).object();
    file.close();

    QString curSuffix = obj.value("CurSuffix").toString();
    if (curSuffix.isEmpty()) return false;

    static const QString oldDefaultSuffixes =
        ".asf;.avi;.exe;.iso;.mp3;.mpeg;.mpg;.mpga;"
        ".ra;.rar;.rm;.rmvb;.tar;.wma;.wmp;.wmv;.mov;"
        ".zip;.3gp;.chm;.mdf;.torrent;.jar;.msi;.arj;."
        "bin;.dll;.psd;.hqx;.sit;.lzh;.gz;.tgz;.xlsx;"
        ".xls;.doc;.docx;.ppt;.pptx;.flv;.swf;.mkv;.tp;"
        ".ts;.flac;.ape;.wav;.aac;.txt;.dat;.7z;.ttf;.bat;"
        ".xv;.xvx;.pdf;.mp4;.apk;.ipa;.epub;.mobi;.deb;.sisx;.cab;.pxl;";
    static const QString newSuffixes = ".jpg;.jpeg;.png;.gif;.bmp;.svg;";

    QSet<QString> oldSet;
    for (const QString &s : oldDefaultSuffixes.split(';')) {
        QString t = s.trimmed();
        if (!t.isEmpty()) oldSet.insert(t);
    }
    QSet<QString> curSet;
    for (const QString &s : curSuffix.split(';')) {
        QString t = s.trimmed();
        if (!t.isEmpty()) curSet.insert(t);
    }

    for (const QString &s : oldSet) {
        if (!curSet.contains(s)) return false;
    }

    QString migrated = curSuffix;
    if (!migrated.endsWith(';')) migrated += ';';
    bool changed = false;
    for (const QString &s : newSuffixes.split(';')) {
        QString t = s.trimmed();
        if (!t.isEmpty() && !curSet.contains(t)) {
            migrated += t + ';';
            changed = true;
        }
    }
    if (!changed) return false;

    obj["CurSuffix"] = migrated;
    QByteArray data = QJsonDocument(obj).toJson();

    QString tempPath = configPath + ".tmp";
    QFile tempFile(tempPath);
    if (!tempFile.open(QIODevice::WriteOnly)) {
        qWarning() << "Failed to create temp file for migration:" << tempPath;
        if (ok) *ok = false;
        return false;
    }
    qint64 written = tempFile.write(data);
    if (written != data.size()) {
        qWarning() << "Failed to write config data: written" << written << "expected" << data.size();
        tempFile.close();
        QFile::remove(tempPath);
        if (ok) *ok = false;
        return false;
    }
    if (!tempFile.flush()) {
        qWarning() << "Failed to flush config data:" << tempPath;
        tempFile.close();
        QFile::remove(tempPath);
        if (ok) *ok = false;
        return false;
    }
    tempFile.close();
    if (tempFile.error() != QFile::NoError) {
        qWarning() << "Error after closing temp file:" << tempPath;
        QFile::remove(tempPath);
        if (ok) *ok = false;
        return false;
    }
    if (::rename(tempPath.toUtf8().constData(),
                 configPath.toUtf8().constData()) != 0) {
        qWarning() << "Failed to atomically replace config file:" << configPath;
        QFile::remove(tempPath);
        if (ok) *ok = false;
        return false;
    }
    return true;
}

QJsonObject ClipboardTimer::loadHttpAdvancedConfig()
{
    QString configPath = QString("%1/%2/%3/httpAdvanced.json")
                       .arg(QStandardPaths::writableLocation(QStandardPaths::ConfigLocation))
                       .arg(qApp->organizationName())
                       .arg(qApp->applicationName());
    ensureDefaultConfig(configPath);
    migrateHttpAdvancedConfig(configPath);

    QFile file(configPath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Failed to open config file:" << configPath;
        QFile defaultFile(CONTENT_HTTP_ADVANCED_PATH);
        if (defaultFile.open(QIODevice::ReadOnly)) {
            return QJsonDocument::fromJson(defaultFile.readAll()).object();
        }
        return QJsonObject();
    }
    QJsonObject obj = QJsonDocument::fromJson(file.readAll()).object();
    file.close();

    QString curSuffix = obj.value("CurSuffix").toString();
    if (curSuffix.isEmpty()) {
        QFile defaultFile(CONTENT_HTTP_ADVANCED_PATH);
        if (defaultFile.open(QIODevice::ReadOnly)) {
            return QJsonDocument::fromJson(defaultFile.readAll()).object();
        }
        return QJsonObject();
    }

    return obj;
}
QStringList ClipboardTimer::getTypeList()
{
    QJsonObject obj = loadHttpAdvancedConfig();
    QString defaultSuffix = obj.value("CurSuffix").toString();
    defaultSuffix.remove('.');
    QStringList defaulList = defaultSuffix.split(";");
    defaulList.removeAll("metalink");
    defaulList.removeAll("torrent");
    return defaulList;
}

QStringList ClipboardTimer::getWebList()
{
    QJsonObject obj = loadHttpAdvancedConfig();
    QString curWeb = obj.value("CurWeb").toString();
    return midWebList(curWeb.split("\n"));
}

bool ClipboardTimer::isWebFormat(QString url)
{

    url = url.mid(url.indexOf("//")+2);
    url = url.mid(0,url.indexOf("/"));
    QStringList webList =getWebList();
    QString webUrl;
    for (int i = 0; i < webList.size(); i++) {
        if(webList[i].simplified().isEmpty()){
            continue;
        }
        if(url == webList[i]){
            return false;
        }
    }
    return true;
}

QStringList ClipboardTimer::midWebList(QStringList webList)
{
    for (int i = 0; i < webList.size() ; ++i) {
        if (!((-1 == webList[i].indexOf("ftp:")) && (-1 == webList[i].indexOf("http://")) && (-1 == webList[i].indexOf("https://")))) {
            webList[i] = webList[i].mid(webList[i].indexOf("//")+2);
        }
        if(webList[i].contains("/")){
            webList[i] = webList[i].mid(0,webList[i].indexOf("/"));
        }
    }
    return webList;
}






