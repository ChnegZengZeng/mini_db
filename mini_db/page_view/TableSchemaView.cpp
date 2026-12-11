#include "pch.h"
#include "DiskManager.h"
#include "TableSchemaView.h"
#include "TableDataView.h"

namespace mini_db
{
	TableSchemaView::TableSchemaView()
	{
	}
	TableSchemaView::~TableSchemaView() = default;

	//创建空页
	uint32_t TableSchemaView::Create()
	{
		//1 创建自身和被代理页对象
		page_frame_ = std::make_unique<Page>();
		//2 初始化自身和被代理对象，并创建磁盘页
		this->fileds_.clear();
		return page_frame_->Create(Page::PageType::TableMeta);
	}

	const std::vector<std::unique_ptr<TableMetaFiledsSlotRecord>>& TableSchemaView::Fileds() const
	{
		// TODO: 在此处插入 return 语句
		return fileds_;
	}

	const std::vector< std::unique_ptr<Index>>& TableSchemaView::Indexs()
	{
		// TODO: 在此处插入 return 语句
		return indexs_;
	}

	const std::unique_ptr<TableDataView>& TableSchemaView::GetTableData()
	{
		// TODO: 在此处插入 return 语句
		return table_data_;
	}

	bool TableSchemaView::CreateTableData()
	{
		do
		{
			table_data_ = std::make_unique<TableDataView>(this);
			uint32_t table_data_page_id = table_data_->Create();
			if (!(page_frame_->InsertTableMetaDataRecord(table_data_page_id))) break;
			return true;
		} while (true);
		return false;
	}

	//将字段挂载到table_meta上，并且更新table_meta持有的页数据，并更新其磁盘页
	bool TableSchemaView::AppendFiled(const Filed& filed)
	{
		do
		{
			//检查filed_record是否存在
			//创建filed_record对象, 初始化
			TableMetaFiledsSlotRecord filed_record;
			filed_record.data_type_ = filed.data_type_;
			filed_record.capacity_ = filed.data_len_;
			memcpy(filed_record.desc_, filed.desc_, 128);
			filed_record.field_name_ = filed.field_name_;
			filed_record.field_name_len_ = filed.field_name_len_;
			filed_record.flag_ = filed.flag_;
			filed_record.nullable_ = filed.nullable_;
			filed_record.order_ = filed.order_;

			//将filed_record对象挂载到table_meta代理上. 
			fileds_.emplace_back(std::make_unique<TableMetaFiledsSlotRecord>(filed_record));
			//更新table_meta持有的页数据,并更新磁盘页
			if (!(page_frame_->AppendTableMetaRecord(filed_record))) break;
			return true;
		} while (true);
		return false;
	}

	bool TableSchemaView::AppendFileds(const std::vector<Filed>& fileds)
	{
		do
		{
			//将字段挂载到table_meta上
			std::vector<TableMetaFiledsSlotRecord> filed_records;
			filed_records.resize(fileds.size());
			for (size_t i = 0; i < fileds.size(); i++)
			{
				auto& filed_record = filed_records[i];
				const auto& filed = fileds[i];

				filed_record.data_type_ = filed.data_type_;
				filed_record.capacity_ = filed.data_len_;
				memcpy(filed_record.desc_, filed.desc_, 128);
				filed_record.field_name_ = filed.field_name_;
				filed_record.field_name_len_ = filed.field_name_len_;
				filed_record.flag_ = filed.flag_;
				filed_record.nullable_ = filed.nullable_;
				filed_record.order_ = filed.order_;

				fileds_.emplace_back(std::make_unique<TableMetaFiledsSlotRecord>(filed_record));
			}
			//更新table_meta持有的页数据,并更新磁盘页
			if (!(page_frame_->AppendTableMetaRecords(filed_records))) break;
			return true;
		} while (true);
		return false;
	}

	bool TableSchemaView::AppendIndex(std::unique_ptr<Index> index)
	{
		return false;
	}

	bool TableSchemaView::Decode()
	{
		page_id_ = page_frame_->Header().page_id_;

		auto proc_record = [this](const Page::SlotRecord& page_record)
		{
				switch (page_record.type_)
				{
				case Page::RecordType::TableSchemaFiledRecord:
				{
					TableSchemaFiledRecord filed_info;
					filed_info.Decode(page_record);
					fileds_.emplace_back(filed_info);//挂载字段到当前表结构
				}break;
				case Page::RecordType::TableSchemaDataPageRecord:
				{
					TableSchemaDataRecord  data_page_info;
					data_page_info.Decode(page_record);//表数据页信息
					if (data_page_info.data_page_id_ != InvalidPageId)
					{//挂在数据页代理,根页数据先不挂载
						table_data_ = std::make_unique<TableDataView>(this);
					}
				}break;
				}
		};
		page_frame_->ForEach(proc_record);
	}

	bool TableSchemaView::Load(uint32_t page_id)
	{
		page_frame_ = std::make_unique<Page>();
		if (!page_frame_->Serialize(SerializeDirection::FromDisk, page_id))
		{
			page_frame_->AllocatePage(Page::PageType::TableSchema);
		}
		Decode();
		return true;
	}
}


