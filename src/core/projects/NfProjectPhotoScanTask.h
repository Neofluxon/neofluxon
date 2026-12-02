/**
 * File name: NfProjectPhotoScanTask.h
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

#ifndef NF_PROJECT_PHOTOSCAN_TASK_H
#define NF_PROJECT_PHOTOSCAN_TASK_H

#include "NfTask.h"
#include "NfProjectPhotoSource.h"
#include "NfPhoto.h"

#include <vector>

namespace NfCore {

class NfProjectsManager;

class NfProjectPhotoScanTask : public NfTask {
public:
        NfProjectPhotoScanTask(const NfProjectPhotoSource& source,
                               NfProjectsManager *projects);
        NfProjectPhotoScanTask(NfProjectPhotoScanTask&&) noexcept = default;
        NfProjectPhotoScanTask& operator=(NfProjectPhotoScanTask&&) noexcept = default;
        NfProjectPhotoScanTask(const NfProjectPhotoScanTask&) = delete;
        NfProjectPhotoScanTask& operator=(const NfProjectPhotoScanTask&) = delete;
        ~NfProjectPhotoScanTask();
        TaskStatus execute() override;
        std::vector<NfPhoto> takePhotos();

 private:
        NfProjectPhotoSource m_source;
        NfProjectsManager *m_projects;
        std::vector<NfPhoto> m_photos;
};

} // namespace NfCore

#endif // NF_PROJECT_PHOTOSCAN_TASK_H
