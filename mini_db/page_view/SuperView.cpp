#include "../common/pch.h"
#include "SuperView.h"
#include "../storage/DiskManager.h"
#include "CatalogView.h"

namespace mini_db
{
    SuperView& g_super_meta = SuperView::Instance();


    SuperView::SuperView()
    {
    }

    bool SuperView::Init(uint32_t page_size)
    {
        const std::string db_file_name = "mini_db.db";
        Page::size = page_size;
        DiskManager::Instance().SetBDFileName(db_file_name);

        DiskManager::Instance().Init();

        Load();
        return true;
    }

    bool SuperView::Decode()
    {
        page_id_ = page_frame_->Header().page_id_;

        auto proc_record = [&](const Page::SlotRecord& page_record) 
        {
            SuperRecord catalog_info;
            catalog_info.Decode(page_record);
            //加载catalog_
            if (catalog_info.catalog_root_page_id_ != InvalidPageId)
            {
                catalog_ = std::make_unique<CatalogView>();
                //加载catalog_页信息,加载动作有page完成
                if (!(catalog_->Load(catalog_info.catalog_root_page_id_))) return false;

            }
        };

        page_frame_->ForEach(proc_record);

        return true;
    }
    
    bool SuperView::Load()
    {
        //page_id -> page
        page_frame_ = std::make_unique<Page>();
        if (!page_frame_->Serialize(SerializeDirection::FromDisk, SuperPageID))
        {
            //创建一帧空引导页
            page_frame_->AllocatePage(Page::PageType::Super);
        }
        //page frame => this
        Decode();
    }
   
    bool SuperView::CreateCatalog(std::string version, std::string super_name, std::string catalog_name)
    {
        do
        {
            //检查catalog是否存在或是否已有不一样的catalog
            auto& records =  page_frame_->GetSlotRecords();
            if (records.size() == 1)
            {
                auto* record = dynamic_cast<SuperSlotRecord*>(records[0].get());
                if (record->catalog_name_ == catalog_name) return true;
                //已经有不同名字的catalog了, 重置当前页以及槽记录
                return page_->ResetPage();
            }
            //创建catalog 代理对象、被代理页对象，以及初始化他们，并且创建磁盘页
            catalog_ = std::make_unique<CatalogView>();
            
            //将catalog代理挂载到super代理上.
            uint32_t catalog_page_id = catalog_->Create();
            //更新super_meta持有的页数据,并更新磁盘页
            if (!(page_->AppendSuperRecord(version, super_name, catalog_name, catalog_page_id))) break;;
            return true;
        } while (true);
        return false;
    }

    bool SuperView::DeleteRecord(std::string name)
    {
        return false;
    }
}