// SPDX-FileCopyrightText: 2022-2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @copyright 2020-2020 Uniontech Technology Co., Ltd.
 *
 * @file headerView.cpp
 *
 * @brief 表头
 *
 * @date 2020-06-09 09:59
 *
 * Author: zhaoyue  <zhaoyue@uniontech.com>
 *
 * Maintainer: zhaoyue  <zhaoyue@uniontech.com>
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

#include "headerView.h"
#include <QDebug>
#include "ddlog.h"

DownloadHeaderView::DownloadHeaderView(Qt::Orientation orientation, QWidget *parent)
    : QHeaderView(orientation, parent)
{
    qCDebug(downloaderLog) << "Initializing DownloadHeaderView";
    m_headerCbx = new QCheckBox(this);
    m_headerCbx->setFocusPolicy(Qt::NoFocus);
    qCDebug(downloaderLog) << "Created header checkbox";

    // connect(m_headerCbx,&DCheckBox::stateChanged,this,&HeaderView::get_stateChanged);
    connect(m_headerCbx,
            &DCheckBox::clicked,
            this,
            &DownloadHeaderView::Statechanged);
    qCDebug(downloaderLog) << "Connected checkbox signals";
    connect(DGuiApplicationHelper::instance(),
            &DGuiApplicationHelper::paletteTypeChanged,
            this,
            &DownloadHeaderView::onPalettetypechanged);

    connect(DGuiApplicationHelper::instance(),
            &DGuiApplicationHelper::themeTypeChanged,
            this,
            &DownloadHeaderView::onPalettetypechanged);

    m_headerCbx->setFixedSize(20, 20);
    m_headerCbx->setVisible(true);
    //setSectionResizeMode(QHeaderView::ResizeToContents); // 设置resize模式自适应，不能由程序和用户更改

    if (DGuiApplicationHelper::instance()->themeType() == 2) {
        qCDebug(downloaderLog) << "[DownloadHeaderView] Setting dark theme";
        onPalettetypechanged(DGuiApplicationHelper::ColorType::DarkType);
    } else {
        qCDebug(downloaderLog) << "[DownloadHeaderView] Setting light theme";
        onPalettetypechanged(DGuiApplicationHelper::ColorType::LightType);
    }
    setSortIndicatorShown(true);
    setSectionsClickable(true);
    qCDebug(downloaderLog) << "[DownloadHeaderView] Constructor ended";
}

DownloadHeaderView::~DownloadHeaderView()
{
    // qDebug() << "Destroying DownloadHeaderView";
    delete (m_headerCbx);
}

void DownloadHeaderView::updateGeometries()
{
    qCDebug(downloaderLog) << "Updating header geometries";
    m_headerCbx->resize(this->height()-2, this->height()-2);
    m_headerCbx->move(sectionPosition(0) + 5, 1);
    QHeaderView::updateGeometries();
    qCDebug(downloaderLog) << "[DownloadHeaderView] updateGeometries function ended";
}

void DownloadHeaderView::onHeaderChecked(bool checked)
{
    qCDebug(downloaderLog) << "Header checkbox state changed to:" << checked;
    m_headerCbx->setChecked(checked);
    qCDebug(downloaderLog) << "[DownloadHeaderView] onHeaderChecked function ended";
}

void DownloadHeaderView::onPalettetypechanged(DGuiApplicationHelper::ColorType type)
{
    qCDebug(downloaderLog) << "Theme type changed to:" << type;
    Q_UNUSED(type);
    QPalette p;

    if (DGuiApplicationHelper::instance()->themeType() == 2) {
        qCDebug(downloaderLog) << "[DownloadHeaderView] Setting dark theme palette";
        p.setBrush(QPalette::Base, DGuiApplicationHelper::instance()->applicationPalette().base());
    } else {
        qCDebug(downloaderLog) << "[DownloadHeaderView] Setting light theme palette";
        p.setColor(QPalette::Base, DGuiApplicationHelper::instance()->applicationPalette().base().color());
    }
    setPalette(p);
    qCDebug(downloaderLog) << "[DownloadHeaderView] onPalettetypechanged function ended";
}
