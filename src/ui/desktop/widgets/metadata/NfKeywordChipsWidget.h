/**
 * File name: NfKeywordChipsWidget.h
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
 * Neofluxon is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef NF_KEYWORD_CHIPS_WIDGET_H
#define NF_KEYWORD_CHIPS_WIDGET_H

#include "NfPhotoMetadataModel.h"
//#include "core/metadata/NfPhotoMetadata.h"

#include <QWidget>

#include <vector>

class QToolButton;

namespace NfCore {
class NfKeywordPath;
}

namespace NfDesktop {

class NfFlowContainer;

class NfKeywordChipsWidget : public QWidget
{
        Q_OBJECT

public:
        explicit NfKeywordChipsWidget(QWidget* parent = nullptr);
        void setKeywords(const std::vector<NfCore::NfKeywordPath>& keywords);
        bool hasHeightForWidth() const override;
        int heightForWidth(int width) const override;
        QSize sizeHint() const override;

signals:
        void addKeywordRequested();
        void removeKeywordRequested(qint64 keywordId);

private:
        QWidget* createChip(const NfCore::NfKeywordPath& keyword);

        NfFlowContainer* m_flowContainer{nullptr};
        QToolButton* m_addButton{nullptr};
};

} // namespace NfDesktop

#endif // NF_KEYWORD_CHIPS_WIDGET_H
