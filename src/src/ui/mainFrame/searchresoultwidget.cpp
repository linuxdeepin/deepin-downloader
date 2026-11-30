// SPDX-FileCopyrightText: 2022-2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 * @copyright 2021-2021 Uniontech Technology Co., Ltd.
 *
 * @file searchresoultwidget.cpp
 *
 * @brief 搜索框类
 *
 * @date 2021-01-08 15:22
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
 **/


#include "searchresoultwidget.h"
#include <QListWidgetItem>
#include <QWidget>
#include <QKeyEvent>
#include <QStyledItemDelegate>
#include <QPainter>
#include <QStyleOptionViewItem>
#include <dplatformwindowhandle.h>
#include "global.h"
#include <DGuiApplicationHelper>


class SearchItemDelegate : public QStyledItemDelegate
{
public:
    explicit SearchItemDelegate(QObject *parent = nullptr)
        : QStyledItemDelegate(parent) {}

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);

        const bool isSelected = option.state & QStyle::State_Selected;

        if (isSelected) {
            painter->fillRect(option.rect, opt.palette.highlight());
        }

        QSize decSize = option.decorationSize;
        if (decSize.isEmpty()) {
            decSize = QSize(12, 12);
        }
        QRect iconRect(option.rect.x() + 4,
                       option.rect.y() + (option.rect.height() - decSize.height()) / 2,
                       decSize.width(),
                       decSize.height());
        if (!opt.icon.isNull()) {
            if (isSelected) {
                QPixmap pix = opt.icon.pixmap(decSize);
                QPainter p(&pix);
                p.setCompositionMode(QPainter::CompositionMode_SourceIn);
                p.fillRect(pix.rect(), opt.palette.color(QPalette::HighlightedText));
                p.end();
                painter->drawPixmap(iconRect.topLeft(), pix);
            } else {
                opt.icon.paint(painter, iconRect);
            }
        }

        QRect textRect = option.rect;
        textRect.setLeft(iconRect.right() + 6);
        textRect.setRight(option.rect.right() - 6);
        QString elided = painter->fontMetrics().elidedText(
            opt.text, Qt::ElideRight, textRect.width());
        painter->setPen(isSelected ? opt.palette.color(QPalette::HighlightedText)
                                   : opt.palette.text().color());
        painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, elided);

        painter->restore();
    }
};

SearchResoultWidget::SearchResoultWidget(QWidget *parent)
    : QListWidget(parent)
{
    setMinimumWidth(380);
    setFixedHeight(280);
    m_handle = new DPlatformWindowHandle(this, this);
    m_handle->setWindowRadius(18);
    setIconSize(QSize(12, 12));
    setSpacing(2);
    setItemDelegate(new SearchItemDelegate(this));
}

void SearchResoultWidget::setData(QList<QString> &taskIDList,
                                  QList<int> &taskStatusList, QList<QString> &tasknameList)
{
    this->clear();
    bool first = true;
    for(int i = 0; i< taskIDList.count(); i++){
        QListWidgetItem *item = new QListWidgetItem;
        QString text = "   ";
        if(taskStatusList.at(i) == Global::Complete) {
            if (DGuiApplicationHelper::instance()->themeType() == DGuiApplicationHelper::DarkType) {
                item->setIcon(QIcon::fromTheme("dcc_print_done_dark", QIcon(":/icons/deepin/builtin/dark/actions/dcc_print_done_dark_11px.svg")));
            } else if (DGuiApplicationHelper::instance()->themeType() == DGuiApplicationHelper::LightType) {
                item->setIcon(QIcon::fromTheme("dcc_print_done", QIcon(":/icons/deepin/builtin/light/actions/dcc_print_done_11px.svg")));
            }
            text += tr("Completed");
            item->setData(Qt::UserRole, "Completed");
        } else if(taskStatusList.at(i) == Global::Removed) {
            if (DGuiApplicationHelper::instance()->themeType() == DGuiApplicationHelper::DarkType) {
                item->setIcon(QIcon::fromTheme("dcc_list_delete_dark", QIcon(":/icons/deepin/builtin/dark/actions/dcc_list_delete_dark_11px.svg")));
            } else if (DGuiApplicationHelper::instance()->themeType() == DGuiApplicationHelper::LightType) {
                item->setIcon(QIcon::fromTheme("dcc_list_delete", QIcon(":/icons/deepin/builtin/light/actions/dcc_list_delete_11px.svg")));
            }
            text += tr("Trash");
            item->setData(Qt::UserRole, "Trash");
        } else {
            if (DGuiApplicationHelper::instance()->themeType() == DGuiApplicationHelper::DarkType) {
                item->setIcon(QIcon::fromTheme("dcc_list_downloading_dark", QIcon(":/icons/deepin/builtin/dark/actions/dcc_list_downloading_dark_11px.svg")));
            } else if (DGuiApplicationHelper::instance()->themeType() == DGuiApplicationHelper::LightType) {
                item->setIcon(QIcon::fromTheme("dcc_list_downloading", QIcon(":/icons/deepin/builtin/light/actions/dcc_list_downloading_11px.svg")));
            }
            text += tr("Downloading");
            item->setData(Qt::UserRole, "Downloading");
        }

        item->setText(text + "  -->  " + tasknameList.at(i));
        item->setData(Qt::WhatsThisRole, taskIDList.at(i));
        item->setData(Qt::AccessibleTextRole, tasknameList.at(i));
        item->setData(Qt::AccessibleDescriptionRole, tasknameList.at(i));

        addItem(item);
        if(first) {
            setCurrentItem(item);
            first = false;
        }
    }

}

void SearchResoultWidget::onKeypressed(Qt::Key k)
{
    QModelIndex index = currentIndex();
    if(k == Qt::Key_Up) {
        if(currentItem() == nullptr){
            setCurrentIndex(index.sibling(0,0));
            return;
        }
        if(index.row() - 1 < 0) {
            return;
        }
        setCurrentIndex(index.sibling
                        (index.row() - 1, index.column()));
    } else if(k == Qt::Key_Down) {
        if(currentItem() == nullptr){
            setCurrentIndex(index.sibling(0,0));
            return;
        }
        if(index.row() + 1 >= count()) {
            return;
        }
        setCurrentIndex(index.sibling
                        (index.row() + 1, index.column()));
    } else if(k == Qt::Key_Enter) {
        if(currentItem() != nullptr) {
            emit itemClicked(currentItem());
        }
    }
}

void SearchResoultWidget::focusOutEvent(QFocusEvent *event)
{
    Q_UNUSED(event);
    this->hide();
}

void SearchResoultWidget::keyPressEvent(QKeyEvent *e)
{
    if(e->key() == Qt::Key_Enter) {
        emit itemClicked(currentItem());
    }
}
