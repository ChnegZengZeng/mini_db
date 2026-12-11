#include "pch.h"
#include "DatabaseView.h"
#include "Page.h"

namespace mini_db
{
	DatabaseView::DatabaseView()
	{
	}
	//创建空页
	uint32_t DatabaseView::Create()
	{
		//1 创建自身和被代理页对象
		page_frame_ = std::make_unique<Page>();
		//2 初始化自身和被代理对象，并创建磁盘页
		this->tables_.clear();
		return page_frame_->Create(Page::PageType::DatabaseView);
	}

	//创建了新的table代理和磁盘页,并将table代理挂载到了database代理上，而且更新了database页数据和database磁盘页.
	bool DatabaseView::CreateTable(std::string name)
	{
		do
		{
			//检查table是否存在
			//创建table 代理对象、被代理页对象，以及初始化他们，并且创建空记录磁盘页
			auto table_meta = std::make_unique<TableSchemaView>();
			uint32_t table_page_id = table_meta->Create();

			//将table代理挂载到database代理上. 参数为pair.first, pair.second
			tables_.emplace(table_page_id, std::move(table_meta));
			//更新database_meta持有的页数据,并更新磁盘页
			if (!(page_frame_->AppendDatabaseRecord(name, table_page_id))) break;
			return true;
		} while (true);
		return false;
	}

	bool DatabaseView::Decode()
	{
		page_id_ = page_frame_->Header().page_id_;

		auto proc_record = [this](const Page::SlotRecord& page_record)
		{//每条记录是一条表元数据

			DatabaseRecord table_info;
			table_info.Decode(page_record);
			if (table_info.table_root_page_id_ != InvalidPageId)
			{
				auto& table_schema = tables_[table_info.table_root_page_id_];
				if (!table_schema)
				{
					table_schema = std::make_unique<TableSchemaView>();
				}
				if (!table_schema->Load(table_info.table_root_page_id_)) return false;
			}
			return true;
		};

		page_frame_->ForEach(proc_record);
		return true;
	}
	bool DatabaseView::Load(uint32_t page_id)
	{
		page_frame_ = std::make_unique<Page>();
		//加载页数据
		if (!page_frame_->Serialize(SerializeDirection::FromDisk, page_id))
		{
			page_frame_->AllocatePage(Page::PageType::Database);
		}
		Decode();
		return true;
	}

	const std::unique_ptr<TableMeta>& DatabaseView::Table(std::string table_name)
	{
		auto& records = page_frame_->GetSlotRecords();
		for (const auto& record : records)
		{
			auto* table_record = dynamic_cast<DatabaseSlotRecord*>(record.get());
			if (!table_record || table_record->table_name_ != table_name)
			{
				continue;
			}

			auto pair = tables_.find(table_record->table_root_page_id_);
			if (pair != tables_.end())
			{
				return pair->second;
			}
			break;
		}

		throw std::runtime_error("table not found: " + table_name);
	}

}