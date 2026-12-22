/**
 * File name: NfLibraryRepresentation.h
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

#ifndef NF_LIBRARY_REPRESENTATION_H
#define NF_LIBRARY_REPRESENTATION_H

#include "NfLibraryTreeNode.h"
#include "NfEquipmentQuery.h"
#include "NfPhoto.h"
#include "NfSourceRecords.h"

#include <memory>
#include <string>
#include <string_view>

namespace NfCore {

class NfRepresentationRecord;
class NfDatabase;
class NfLibraryQuery;
struct NfEquipmentSourceRecord;
struct NfKeywordsSourceRecord;

class NfLibraryRepresentation {
public:
        enum class RepresentationType {
                None,
                Canonical,
                DateTime,
                Equipment,
                Collections,
                Keywords
        };

        NfLibraryRepresentation(NfDatabase *db,
                                int64_t libraryId,
                                RepresentationType t);
        ~NfLibraryRepresentation();
        RepresentationType type() const;
        void setName(std::string_view name);
        const std::string& name();
        NfLibraryTreeNode* getTree();
        std::vector<NfPhoto> queryPhotos(const NfLibraryQuery &query) const;

protected:
        void populateTree(const NfRepresentationRecord *record);
        void populateCanonicalTree(const NfRepresentationRecord* rep);
        void populateDateTimeTree(const NfRepresentationRecord* rep);
        void populateEquipmentTree(const NfRepresentationRecord* rep);
        void populateKeywordsTree(const NfRepresentationRecord* rep);
        void loadCamerasTree(NfLibraryTreeNode* parent,
                             const NfEquipmentSourceRecord* source);
        void loadLensesTree(NfLibraryTreeNode* parent,
                            const NfEquipmentSourceRecord* source);
        NfLibraryTreeNode* findOrCreateChild(NfLibraryTreeNode* parent,
                                             const std::string& name,
                                             NfLibraryTreeNode::NodeType nodeType);
        std::vector<NfPhoto> queryPhotosByPathId(uint64_t id) const;
        std::vector<NfPhoto> queryPhotosByDateRange(const NfDateRange &dateRange) const;
        std::vector<NfPhoto> queryPhotosByEquipment(const NfEquipmentQuery& equipment) const;
        std::vector<NfPhoto> queryPhotosByKeyword(std::int64_t keywordId) const;

private:
        static std::vector<NfPhoto> imageRecordsToPhotos(const NfImageRecords& records);

        NfDatabase* m_database;
        int64_t m_libraryId;
        RepresentationType m_type;
        std::string m_name;
        std::unique_ptr<NfLibraryTreeNode> m_tree;
};

} // namespace NfCore

#endif // NF_LIBRARY_REPRESENTATION_H
