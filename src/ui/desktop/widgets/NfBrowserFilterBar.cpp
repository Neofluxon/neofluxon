/**
 * File name: NfBrowserFilterBar.cpp
 * Project: Neofluxon (a photography workflow software)
 *
 * Copyright (C) 2026 Iurie Nistor
 *
 * This file is part of Neofluxon.
 *
 * Neofluxon is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
 */

#include "NfBrowserFilterBar.h"
#include "NfDesktopStyleResources.h"
#include "NfDesktopContext.h"
#include "NfUiBrowserState.h"
#include "NfUiState.h"

#include <QAction>
#include <QIcon>
#include <QSignalBlocker>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QMenu>
#include <QShortcut>
#include <QShowEvent>
#include <algorithm>

using namespace NfUi;

namespace NfDesktop {

namespace {

class BrowserFilterMenu : public QMenu
{
public:
        using QMenu::QMenu;

protected:
        void showEvent(QShowEvent* event) override
        {
                QMenu::showEvent(event);

                auto* anchor = parentWidget();
                auto* window = anchor ? anchor->window() : nullptr;
                if (!window)
                        return;

                constexpr int edgePadding = 10;
                const QRect windowRect(window->mapToGlobal(window->rect().topLeft()),
                                       window->rect().size());
                const int minX = windowRect.left() + edgePadding;
                const int maxX = windowRect.right() - edgePadding - width() + 1;
                const int x = std::clamp(geometry().x(), minX, std::max(minX, maxX));
                if (x != geometry().x())
                        move(x, geometry().y());
        }
};

QIcon menuStateIcon(const QString& normalPath, const QString& activePath)
{
        QIcon icon(normalPath);
        icon.addFile(activePath, QSize(24, 24), QIcon::Active);
        return icon;
}

bool supportsRatingAndFavoriteFilters(NfUiMode mode)
{
        return mode == NfUiMode::Library || mode == NfUiMode::Folders;
}

}

NfBrowserFilterBar::NfBrowserFilterBar(const NfDesktopContext& context,
                                       NfUiBrowserState* state,
                                       QWidget* parent)
        : NfStyledWidget(parent)
        , m_context{context}
        , m_state{state}
{
        setupUi();
        QObject::connect(m_state,
                         &NfUiBrowserState::formatFilterChanged,
                         this,
                         &NfBrowserFilterBar::updateFormatFilter);
        QObject::connect(m_state,
                         &NfUiBrowserState::ratingFilterChanged,
                         this,
                         &NfBrowserFilterBar::updateFormatFilter);
        QObject::connect(m_state,
                         &NfUiBrowserState::pickStatusFilterChanged,
                         this,
                         &NfBrowserFilterBar::updateFormatFilter);
        QObject::connect(m_state,
                         &NfUiBrowserState::favoriteFilterChanged,
                         this,
                         &NfBrowserFilterBar::updateFormatFilter);
        updateFormatFilter();
}

void NfBrowserFilterBar::setupUi()
{
        auto* layout = new QHBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);

        m_button = new QToolButton(this);
        m_button->setPopupMode(QToolButton::InstantPopup);
        m_button->setIcon(QIcon(NfDesktop::icon("filter.svg")));
        m_button->setIconSize(QSize(18, 18));
        m_button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        m_button->setFixedHeight(32);
        m_button->setAccessibleName(tr("Filter photos"));

        auto* menu = new BrowserFilterMenu(m_button);
        menu->setObjectName("BrowserFilterMenu");

        const auto addFormatAction = [this, menu](const QString& label,
                                                  NfCore::NfPhoto::PhotoFormat format) {
                auto* action = menu->addAction(label);
                action->setCheckable(true);
                m_formatActions.emplace_back(format, action);
                QObject::connect(action, &QAction::toggled, this,
                                 [this, format](bool checked) {
                                         auto formats = m_state->formatFilter();
                                         if (checked)
                                                 formats.insert(format);
                                         else
                                                 formats.erase(format);
                                         m_state->setFormatFilter(formats);
                                 });
        };
        const auto addPickStatusAction = [this, menu](int pickStatus,
                                                      const QString& label) {
                auto* action = menu->addAction(label);
                action->setCheckable(true);
                m_pickStatusActions.emplace_back(pickStatus, action);
                QObject::connect(action, &QAction::toggled, this,
                                 [this, pickStatus](bool checked) {
                                         auto pickStatuses = m_state->pickStatusFilter();
                                         if (checked)
                                                 pickStatuses.insert(pickStatus);
                                         else
                                                 pickStatuses.erase(pickStatus);
                                         m_state->setPickStatusFilter(pickStatuses);
                                 });
        };

        addFormatAction(tr("RAW"), NfCore::NfPhoto::PhotoFormat::Raw);
        addFormatAction(tr("JPEG"), NfCore::NfPhoto::PhotoFormat::Jpeg);
        addFormatAction(tr("PNG"), NfCore::NfPhoto::PhotoFormat::Png);

        if (supportsRatingAndFavoriteFilters(m_context.uiState()->mode())) {
                menu->addSeparator();
                m_favoriteAction = menu->addAction(QIcon(NfDesktop::icon("favorite.svg")),
                                                   tr("Favorites"));
                m_favoriteAction->setCheckable(true);
                QObject::connect(m_favoriteAction, &QAction::toggled, this,
                                 [this](bool checked) {
                                         m_state->setFavoriteFilter(checked);
                                 });

                menu->addSeparator();
                for (int rating = 1; rating <= 5; ++rating) {
                        auto* action = menu->addAction(
                                QIcon(NfDesktop::icon("rating-outline.svg")),
                                tr("%1 star%2").arg(rating).arg(rating == 1 ? "" : "s"));
                        action->setCheckable(true);
                        m_ratingActions.emplace_back(rating, action);
                        QObject::connect(action, &QAction::toggled, this,
                                         [this, rating](bool checked) {
                                                 auto ratings = m_state->ratingFilter();
                                                 if (checked)
                                                         ratings.insert(rating);
                                                 else
                                                         ratings.erase(rating);
                                                 m_state->setRatingFilter(ratings);
                                         });
                }

                auto keySequence = QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F);
                auto* toggleFavoritesShortcut = new QShortcut(keySequence, this);
                toggleFavoritesShortcut->setContext(Qt::WindowShortcut);
                QObject::connect(toggleFavoritesShortcut,
                                 &QShortcut::activated,
                                 this,
                                 &NfBrowserFilterBar::toggleFavoriteFilter);
        } else if (m_context.uiState()->mode() == NfUiMode::Project) {
                menu->addSeparator();
                addPickStatusAction(1, tr("Picked"));
                addPickStatusAction(0, tr("Unpicked"));
                addPickStatusAction(-1, tr("Rejected"));
        }

        menu->addSeparator();
        m_clearAction = menu->addAction(tr("Clear all filters"));
        QObject::connect(m_clearAction, &QAction::triggered,
                         this, &NfBrowserFilterBar::clearFilters);

        auto keySequence = QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_C);
        auto* clearFiltersShortcut = new QShortcut(keySequence, this);
        clearFiltersShortcut->setContext(Qt::WindowShortcut);
        QObject::connect(clearFiltersShortcut,
                         &QShortcut::activated,
                         this,
                         &NfBrowserFilterBar::clearFilters);

        m_button->setMenu(menu);

        layout->addWidget(m_button, 0, Qt::AlignVCenter);
}

void NfBrowserFilterBar::clearFilters()
{
        m_state->setFormatFilter({});
        if (supportsRatingAndFavoriteFilters(m_context.uiState()->mode())) {
                m_state->setRatingFilter({});
                m_state->setFavoriteFilter(false);
        } else if (m_context.uiState()->mode() == NfUiMode::Project) {
                m_state->setPickStatusFilter({});
        }
}

void NfBrowserFilterBar::toggleFavoriteFilter()
{
        if (supportsRatingAndFavoriteFilters(m_context.uiState()->mode()))
                m_state->setFavoriteFilter(!m_state->favoriteFilter());
}

void NfBrowserFilterBar::updateFormatFilter()
{
        const auto& formats = m_state->formatFilter();
        for (const auto& [format, action] : m_formatActions) {
                const QSignalBlocker blocker(action);
                action->setChecked(formats.contains(format));
        }

        int activeCount = static_cast<int>(formats.size());
        if (supportsRatingAndFavoriteFilters(m_context.uiState()->mode())) {
                const auto& ratings = m_state->ratingFilter();
                for (const auto& [rating, action] : m_ratingActions) {
                        const QSignalBlocker blocker(action);
                        const bool checked = ratings.contains(rating);
                        action->setChecked(checked);
                        action->setIcon(menuStateIcon(
                                checked ? NfDesktop::icon("rating.svg")
                                        : NfDesktop::icon("rating-outline.svg"),
                                checked ? NfDesktop::icon("rating-active.svg")
                                        : NfDesktop::icon("rating-outline-active.svg")));
                }

                const QSignalBlocker blocker(m_favoriteAction);
                const bool favorite = m_state->favoriteFilter();
                m_favoriteAction->setChecked(favorite);
                m_favoriteAction->setIcon(menuStateIcon(
                        favorite ? NfDesktop::icon("favorite.svg")
                                 : NfDesktop::icon("favorite-outline.svg"),
                        NfDesktop::icon("favorite.svg")));
                activeCount += static_cast<int>(ratings.size())
                               + (m_state->favoriteFilter() ? 1 : 0);
        } else if (m_context.uiState()->mode() == NfUiMode::Project) {
                const auto& pickStatuses = m_state->pickStatusFilter();
                for (const auto& [pickStatus, action] : m_pickStatusActions) {
                        const QSignalBlocker blocker(action);
                        action->setChecked(pickStatuses.contains(pickStatus));
                }
                activeCount += static_cast<int>(pickStatuses.size());
        }

        m_clearAction->setEnabled(activeCount > 0);
        m_button->setText(activeCount > 0 ? QString::number(activeCount) : QString());
        m_button->setToolTip(activeCount == 0
                             ? tr("Filter photos")
                             : tr("Filter photos (%1 active)").arg(activeCount));
}

} // namespace NfDesktop
