#include "pch.h"
#include "CatalogView.h"
#include "DiskManager.h"

namespace mini_db 
{
	CatalogView::CatalogView()
	{
	}

	uint32_t CatalogView::Create()
	{
		//1 创建自身和被代理页对象
		page_frame_ = std::make_unique<Page>();
		//2 初始化自身和被代理对象，并创建磁盘页
		this->databases_.clear();
		return page_frame_->Create(Page::PageType::CatlogMeta);
	}
	bool CatalogView::Decode()
	{
		page_id_ = page_frame_->Header().page_id_;

		auto proc_record = [this](const Page::SlotRecord& page_frame_record) 
		{//每条记录是一条数据库元数据
			CatalogRecord catalog_record;
			catalog_record.Decode(page_frame_record);
			if (catalog_record.database_root_page_id_ != InvalidPageId)
			{
				std::unique_ptr<DatabaseView>& db = databases_[catalog_record.database_root_page_id_];
				if (!db)
				{//是新构建的空value,那就重新分配动态对象,否则就直接使用已有对象
					db = std::make_unique<DatabaseView>();
				}
				if(!db->Load(catalog_record.database_root_page_id_)) return false;
			}
			return true;
		};

		page_frame_->ForEach(proc_record);
		return true;
	}

	bool CatalogView::Load(uint32_t page_id)
	{
		page_frame_ = std::make_unique<Page>();
		if (!page_frame_->Serialize(SerializeDirection::FromDisk,	page_id))
		{
			page_frame_->AllocatePage(Page::PageType::Catalog);
		}
		//page_frame -> this
		return Decode();
	}

	bool CatalogView::FlushPage()
	{
		return DiskManager::Instance().WritePage(*page_frame_);
	}
	//创建了新的database代理和磁盘页,并将database代理挂载到了catalog代理上，而且更新了catalog页数据和catalog磁盘页.
	bool CatalogView::CreateDatabase(std::string name)
	{
		do
		{
			//检查database是否存在
			//创建database 代理对象、被代理页对象，以及初始化他们，并且创建空记录磁盘页
			auto db_meta = std::make_unique<DatabaseView>();
			uint32_t database_page_id =  db_meta->Create();

			//将database代理挂载到catalog代理上. 参数为pair.first, pair.second
			databases_.emplace(database_page_id, std::move(db_meta));
			//更新catalog_meta持有的页数据,并更新磁盘页
			if (!(page_frame_->AppendCatalogRecord(name,database_page_id))) break;;
			return true;
		} while (true);
		return false;
	}

	const std::unique_ptr<DatabaseView>& CatalogView::Database(std::string database_name)
	{
		auto& records = page_frame_->GetSlotRecords();
		for (const auto& record : records)
		{
			auto* catalog_record = dynamic_cast<CatalogSlotRecord*>(record.get());
			if (!catalog_record || catalog_record->db_name_ != database_name)
			{
				continue;
			}

			auto pair = databases_.find(catalog_record->database_root_page_frame_id_);
			if (pair != databases_.end())
			{
				return pair->second;
			}
			break;
		}

		throw std::runtime_error("database not found: " + database_name);
	}
}
