// SPDX-FileCopyrightText: 2022-2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include <iostream>
#include "gtest/gtest.h"
#include "clipboardtimer.h"
#include <QClipboard>
#include <QMimeData>
#include <QObject>
#include <QJsonObject>
#include <QJsonDocument>
#include <QDir>
#include <QCoreApplication>

class ut_clipboardTimer : public ::testing::Test
{
protected:
    ut_clipboardTimer()
    {
    }

    virtual ~ut_clipboardTimer()
    {
    }
};

TEST_F(ut_clipboardTimer, checkClipboardHasUrl)
{
    ClipboardTimer *c = new ClipboardTimer;
    QClipboard *clipboard = QApplication::clipboard();
    clipboard->setText("111111111");
    c->checkClipboardHasUrl();
    c->isMagnetFormat("111");
    c->isMagnetFormat("magnet:?xt=urn:btih:111");
    c->isHttpFormat("111");
    c->isHttpFormat("http://111.txt");
    c->isHttpFormat("http://111.tx");
    c->isBtFormat("111");
    c->isBtFormat("http://111.txt");
    c->isBtFormat("http://111.torrent");
    c->isMlFormat("111");
    c->isMlFormat("http://111.txt");
    c->isMlFormat("http://111.torrent");
    c->getTypeList();
    c->getWebList();
    c->isWebFormat("http://11.txt");
    QStringList list;
    list << "111"<< "222";
    c->midWebList(list);



//    QMimeData mimeData;
//    mimeData.setText("Text");
//    mimeData.setData("TIMESTAMP", "111");
//    clipboard->setMimeData(&mimeData);
//    c->m_timeStamp = "111";
//    c->checkClipboardHasUrl();

//    mimeData.setData("FROM_DEEPIN_CLIPBOARD_MANAGER", "1");
//    mimeData.setData("TIMESTAMP", "1");
//    clipboard->setMimeData(&mimeData);
//    c->checkClipboardHasUrl();

//    mimeData.setData("FROM_DEEPIN_CLIPBOARD_MANAGER", "0");
//    QClipboard *clipboard1 = QApplication::clipboard();
//    clipboard1->setText("magnet:?xt=urn:btih:0FC4D73CCC9E6AC29A1B10DDCC3696E81D6CACAF");
//    c->checkClipboardHasUrl();
//    delete c;
//    c = nullptr;
    //  c->~ClipboardTimer();
    if(c != nullptr){
        delete c;
        c = nullptr;
    }

}


TEST_F(ut_clipboardTimer, loadHttpAdvancedConfigReturnsImageSuffixes)
{
    ClipboardTimer *c = new ClipboardTimer;
    QJsonObject obj = c->loadHttpAdvancedConfig();
    QString curSuffix = obj.value("CurSuffix").toString();
    ASSERT_FALSE(curSuffix.isEmpty()) << "CurSuffix should not be empty after config load";
    EXPECT_TRUE(curSuffix.contains(".jpg")) << "CurSuffix should contain .jpg";
    EXPECT_TRUE(curSuffix.contains(".jpeg")) << "CurSuffix should contain .jpeg";
    EXPECT_TRUE(curSuffix.contains(".png")) << "CurSuffix should contain .png";
    EXPECT_TRUE(curSuffix.contains(".gif")) << "CurSuffix should contain .gif";
    EXPECT_TRUE(curSuffix.contains(".bmp")) << "CurSuffix should contain .bmp";
    EXPECT_TRUE(curSuffix.contains(".svg")) << "CurSuffix should contain .svg";
    QStringList typeList = c->getTypeList();
    ASSERT_FALSE(typeList.isEmpty()) << "getTypeList should not be empty";
    EXPECT_TRUE(typeList.contains("jpg")) << "getTypeList should contain jpg";
    EXPECT_TRUE(typeList.contains("png")) << "getTypeList should contain png";
    EXPECT_TRUE(typeList.contains("gif")) << "getTypeList should contain gif";
    delete c;
}

TEST_F(ut_clipboardTimer, migrateHttpAdvancedConfigAppendsMissingSuffixes)
{
    QString tempDir = QDir::tempPath() + "/ut_migrate_test_" +
                      QString::number(QCoreApplication::applicationPid());
    ASSERT_TRUE(QDir().mkpath(tempDir)) << "Failed to create temp dir for test";
    QString configPath = tempDir + "/httpAdvanced.json";

    // Config with old defaults + .png but missing .jpg/.jpeg/.gif/.bmp/.svg
    QJsonObject obj;
    obj["CurSuffix"] = QString(".asf;.avi;.exe;.iso;.mp3;.mpeg;.mpg;.mpga;"
        ".ra;.rar;.rm;.rmvb;.tar;.wma;.wmp;.wmv;.mov;"
        ".zip;.3gp;.chm;.mdf;.torrent;.jar;.msi;.arj;."
        "bin;.dll;.psd;.hqx;.sit;.lzh;.gz;.tgz;.xlsx;"
        ".xls;.doc;.docx;.ppt;.pptx;.flv;.swf;.mkv;.tp;"
        ".ts;.flac;.ape;.wav;.aac;.txt;.dat;.7z;.ttf;.bat;"
        ".xv;.xvx;.pdf;.mp4;.apk;.ipa;.epub;.mobi;.deb;.sisx;.cab;.pxl;.png;");
    obj["DefaultSuffix"] = obj["CurSuffix"].toString();
    obj["CurWeb"] = "http://example.com\nhttp://test.com";
    obj["urWeb"] = "http://preserve.com";

    QFile f(configPath);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    f.write(QJsonDocument(obj).toJson());
    f.close();

    // Migration should append missing image suffixes (.jpg, .jpeg, .gif, .bmp, .svg)
    bool ok = true;
    bool result = ClipboardTimer::migrateHttpAdvancedConfig(configPath, &ok);
    EXPECT_TRUE(result) << "Migration should succeed when suffixes need appending";
    EXPECT_TRUE(ok) << "ok out-param should be true on successful migration";

    QFile f2(configPath);
    ASSERT_TRUE(f2.open(QIODevice::ReadOnly));
    QJsonObject migrated = QJsonDocument::fromJson(f2.readAll()).object();
    f2.close();
    QString migratedSuffix = migrated.value("CurSuffix").toString();
    EXPECT_TRUE(migratedSuffix.contains(".jpg")) << "Migrated config should contain .jpg";
    EXPECT_TRUE(migratedSuffix.contains(".jpeg")) << "Migrated config should contain .jpeg";
    EXPECT_TRUE(migratedSuffix.contains(".gif")) << "Migrated config should contain .gif";
    EXPECT_TRUE(migratedSuffix.contains(".bmp")) << "Migrated config should contain .bmp";
    EXPECT_TRUE(migratedSuffix.contains(".svg")) << "Migrated config should contain .svg";
    EXPECT_TRUE(migratedSuffix.contains(".png")) << "Migrated config should still contain .png";

    // Verify CurWeb and urWeb are preserved after migration
    EXPECT_EQ(migrated.value("CurWeb").toString(), obj.value("CurWeb").toString())
        << "CurWeb should be preserved after migration";
    EXPECT_EQ(migrated.value("urWeb").toString(), obj.value("urWeb").toString())
        << "urWeb should be preserved after migration";

    // Second call should be a no-op (all suffixes already present)
    ok = true;
    bool result2 = ClipboardTimer::migrateHttpAdvancedConfig(configPath, &ok);
    EXPECT_FALSE(result2) << "Migration should be no-op when all suffixes present";
    EXPECT_TRUE(ok) << "ok should remain true for no-op migration";

    // Cleanup
    QFile::remove(configPath);
    QDir().rmpath(tempDir);
}

TEST_F(ut_clipboardTimer, getDataChanged)
{
//    ClipboardTimer c;
//    c.getDataChanged();
}
