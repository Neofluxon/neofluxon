/**
 * File name: NfProjectPhotoScanTask.cpp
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

#include "NfProjectPhotoScanTask.h"
#include "NfProjectsManager.h"
#include "NfLogger.h"

namespace NfCore {

NfProjectPhotoScanTask::NfProjectPhotoScanTask(const NfProjectPhotoSource& source,
                                               NfProjectsManager *projects)
        : m_source{source}
        , m_projects{projects}
{
}

NfProjectPhotoScanTask::~NfProjectPhotoScanTask() = default;

NfProjectPhotoScanTask::TaskStatus
NfProjectPhotoScanTask::execute()
{
        NF_LOG_DEBUG("called");
        m_photos = m_projects->queryPhotos(m_source.query());
        return TaskStatus::Success;
}

std::vector<NfPhoto> NfProjectPhotoScanTask::takePhotos()
{
        return std::move(m_photos);
}

} // namespace NfCore
