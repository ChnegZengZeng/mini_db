#pragma once

#include <cstdint>
#include <fstream>
#include <string>

#include "Singleton.h"
#include "Page.h"

namespace mini_db
{

//磁盘IO
class DiskManager : public Singleton<DiskManager>
{
    struct PageAllocater
    {
        explicit PageAllocater(DiskManager& owner)
            : owner_(owner)
        {
        }

        bool LoadPageHeads();

        uint32_t AllocatePageId();

        std::vector<Page::PageHeader> heads_;

    private:
        DiskManager& owner_;
    };

public:
    explicit DiskManager(const std::string file_name = "untiled.db");

    void SetBDFileName(const std::string& file_name);
    bool ReadPage(Page& page);
    bool WritePage(Page& page);

    bool Init();
public:
    PageAllocater page_allocater;
    char page_buffer_[4096];
private:
    std::fstream db_file_; 
    std::vector<std::shared_ptr<Page>> pages_;
    std::vector<uint32_t> page_ids_;
    std::string db_file_name_;
};

} // namespace mini_db
