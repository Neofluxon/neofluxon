/**
 * File name: NfMetadataKeywordSectionWidget.h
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

#ifndef NF_METADATA_KEYWORD_SECTION_WIDGET_H
#define NF_METADATA_KEYWORD_SECTION_WIDGET_H

#include <QWidget>

class QLineEdit;
class QToolButton;
class QKeyEvent;
class QLabel;
class QString;

namespace NfUi {
class NfKeywordHierarchyAdapter;
}

namespace NfDesktop {

class NfPhotoMetadataModel;
class NfKeywordChipsWidget;
class NfKeywordPicker;

class NfMetadataKeywordSectionWidget : public QWidget
{
        Q_OBJECT

public:
        explicit NfMetadataKeywordSectionWidget(NfPhotoMetadataModel *model,
                                                NfUi::NfKeywordHierarchyAdapter* keywordAdapter,
                                                QWidget* parent = nullptr);
        void setModel(NfPhotoMetadataModel* model);

protected slots:
        void showKeywordInput();
        void closeKeywordInput();
        void onAddKeyword();
        bool eventFilter(QObject* watched, QEvent* event) override;

private:
        void setupUi();
        void updateKeywordChips();
        void showKeywordPicker(const QModelIndex& index);

        NfPhotoMetadataModel* m_model;
        QToolButton* m_addButton{nullptr};
        QLineEdit* m_keywordInput{nullptr};
        QLabel* m_errorLabel{nullptr};
        NfKeywordChipsWidget* m_keywordChipsWidget{nullptr};
        NfKeywordPicker* m_keywordPicker{nullptr};
};

} // namespace NfDesktop

#endif // NF_METADATA_KEYWORD_SECTION_WIDGET_H
