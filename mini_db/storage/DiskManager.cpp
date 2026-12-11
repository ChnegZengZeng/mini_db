#include <algorithm>
#include <fstream>

#include "pch.h"
#include "DiskManager.h"

namespace mini_db
{
//初始化列表代表了数据成员如何初始化，它发生在成员初始化阶段，
// （虚基类构造(构造体执行完)-》基类构造(构造体执行完)-》成员初始化(构造体执行完)-》本类构造体执行
DiskManager::DiskManager(const std::string file_name):
    page_allocater(*this)      //构造成员对象
{
}

void DiskManager::SetBDFileName(const std::string& file_name)
{
    db_file_name_ = file_name;
}

//根据页结构反序列化
bool DiskManager::ReadPage(Page& page)
{

    do
    {
        if (!db_file_.is_open() || page.head_.page_id_ == InvalidPageId)
        {
            break;
        }

        const std::streamoff offset =
            static_cast<std::streamoff>(page.head_.page_id_) *
            static_cast<std::streamoff>(page.size);

        db_file_.clear();
        db_file_.seekg(offset, std::ios::beg);

        if (!db_file_)
        {
            break;
        }

        std::fill(page_buffer_, page_buffer_ + page.size, 0);
        db_file_.read(page_buffer_, static_cast<std::streamsize>(page.size));
        if (!db_file_)
        {
            break;
        }

        return db_file_.gcount() == static_cast<std::streamsize>(page.size);
    } while (true);
    
    return false;
    
}
//根据页结构写入
bool DiskManager::WritePage(Page& page)
{

    do
    {
        if (!db_file_.is_open() || page.head_.page_id_ == InvalidPageId)
        {
            break;
        }
        const std::streamoff offset =
            static_cast<std::streamoff>(page.head_.page_id_) *
            static_cast<std::streamoff>(page.size);

        db_file_.clear();
        db_file_.seekp(offset, std::ios::beg);

        if (!db_file_) break;

        db_file_.write(page_buffer_, static_cast<std::streamsize>(page.size));
        db_file_.flush();
        return static_cast<bool>(db_file_);
    } while (true);

    return false;

}
//在构造时没有就绪的资源在这里处理
bool DiskManager::Init()
{

    db_file_.open(db_file_name_.c_str(),
        std::ios::binary | std::ios::in | std::ios::out);

    if (!db_file_.is_open())
    {
        // 文件不存在时创建；使用 app 避免截断已有文件。
        std::ofstream create_file(db_file_name_.c_str(),
            std::ios::binary | std::ios::out | std::ios::app);

        if (!create_file.is_open())
        {
            return false;
        }

        create_file.close();

        db_file_.clear();
        db_file_.open(
            db_file_name_.c_str(),
            std::ios::binary | std::ios::in | std::ios::out);
    }
    return true;
}

bool DiskManager::PageAllocater::LoadPageHeads()
{
    auto& file = owner_.db_file_;
    if (!owner_.db_file_.is_open())
    {
        return false;
    }

    heads_.clear();

    file.clear();
    file.seekg(0, std::ios::end);
    if (!file)
    {
        return false;
    }

    const std::streampos file_end = file.tellg();
    if (file_end == std::streampos(-1))
    {
        return false;
    }

    const std::streamoff file_size = static_cast<std::streamoff>(file_end);
    const std::streamoff page_size = static_cast<std::streamoff>(Page::size);

    if (file_size < 0 || file_size % page_size != 0)
    {
        return false;
    }

    const uint64_t page_count = static_cast<uint64_t>(file_size / page_size);

    if (page_count > static_cast<uint64_t>(heads_.max_size()))
    {
        return false;
    }

    heads_.reserve(static_cast<std::size_t>(page_count));

    for (uint64_t page_id = 0; page_id < page_count; ++page_id)
    {
        const std::streamoff offset =
            static_cast<std::streamoff>(page_id * Page::size);

        file.clear();
        file.seekg(offset, std::ios::beg);
        if (!file)
        {
            heads_.clear();
            return false;
        }

        Page::PageHeader head{};
        uint32_t page_type = 0;

        file.read(reinterpret_cast<char*>(&head.page_id_), sizeof(head.page_id_));
        file.read( reinterpret_cast<char*>(&head.page_type_), sizeof(head.page_type_));
        file.read( reinterpret_cast<char*>(&head.slot_count_), sizeof(head.slot_count_));
        file.read( reinterpret_cast<char*>(&head.slot_end_), sizeof(head.slot_end_));
        file.read(reinterpret_cast<char*>(&head.upper_), sizeof(head.upper_));

        if (!file || head.page_id_ != page_id)
        {
            heads_.clear();
            file.clear();
            return false;
        }

        head.page_type_ = static_cast<Page::PageType>(page_type);
        heads_.push_back(head);
    }

    file.clear();
    return true;
}

uint32_t DiskManager::PageAllocater::AllocatePageId()
{
    uint32_t id;
    owner_.page_allocater.LoadPageHeads();
    for (id = 0; id < heads_.size(); id++)
    {
        if (heads_[id].page_type_ == Page::PageType::Free) {
            break;
        }
    }
    return id;
}

} // namespace mini_db