#if 0
#include <iostream>
#include "pch.h"
#include "Page.h"
#include "DiskManager.h"

namespace mini_db {

	uint32_t Page::size;
	
	Page::Page()
	{
		last_offset_ = 0;

		head_.page_id_ = InvalidPageId;
		head_.page_type_ = PageType::Free;
		head_.slot_count_ = 0;
		head_.slot_end_ = sizeof(PageHeader);
		head_.upper_ = size;

	}

	bool Page::PageHeader::Serialize(char* target, SerializeDirection dir, Page* owner)
	{
		if (dir == SerializeDirection::ToTarget)
		{
			memcpy(target + owner->last_offset_, &this->page_id_, sizeof(page_id_)); owner->last_offset_ += sizeof(page_id_);
			memcpy(target + owner->last_offset_, &this->page_type_, sizeof(page_type_)); owner->last_offset_ += sizeof(page_type_);
			memcpy(target + owner->last_offset_, &this->slot_count_, sizeof(slot_count_)); owner->last_offset_ += sizeof(slot_count_);
			memcpy(target + owner->last_offset_, &this->slot_end_, sizeof(slot_end_)); owner->last_offset_ += sizeof(slot_end_);
			memcpy(target + owner->last_offset_, &this->upper_, sizeof(upper_)); owner->last_offset_ += sizeof(upper_);
			return true;
		}
		else if (dir == SerializeDirection::FromTarget)
		{
			memcpy(&page_id_, target + owner->last_offset_, sizeof(page_id_)); owner->last_offset_ += sizeof(page_id_);
			memcpy(&page_type_, target + owner->last_offset_, sizeof(page_type_)); owner->last_offset_ += sizeof(page_type_);
			memcpy(&slot_count_, target + owner->last_offset_, sizeof(slot_count_)); owner->last_offset_ += sizeof(slot_count_);
			memcpy(&slot_end_, target + owner->last_offset_, sizeof(slot_end_)); owner->last_offset_ += sizeof(slot_end_);
			memcpy(&upper_, target + owner->last_offset_, sizeof(upper_)); owner->last_offset_ += sizeof(upper_);
			//构造多个槽目录,reserve仅仅只会扩容,resize会构造对象
			owner->slot_dirs_.resize(slot_count_);
			return true;
		}
		return false;
	}
	bool Page::SlotDir::Serialize(char* target, SerializeDirection dir, Page* owner)
	{
		if (dir == SerializeDirection::ToTarget)
		{
			memcpy(target + owner->last_offset_, &offset_, sizeof(offset_)); owner->last_offset_ += sizeof(offset_);
			memcpy(target + owner->last_offset_, &length_, sizeof(length_)); owner->last_offset_ += sizeof(length_);
			memcpy(target + owner->last_offset_, &is_delete_, sizeof(is_delete_)); owner->last_offset_ += sizeof(is_delete_);
			owner->head_.slot_end_ = owner->last_offset_;//更新槽目录结尾
			owner->head_.slot_count_++;//更新槽目录数
			return true;
		}
		else if (dir == SerializeDirection::FromTarget)
		{
			memcpy(&offset_, target + owner->last_offset_, sizeof(offset_)); owner->last_offset_ += sizeof(offset_);
			memcpy(&length_, target + owner->last_offset_, sizeof(length_)); owner->last_offset_ += sizeof(length_);
			memcpy(&is_delete_, target + owner->last_offset_, sizeof(is_delete_)); owner->last_offset_ += sizeof(is_delete_);
			if (!is_delete_) 
			{
				SlotRecord::SlotRecordType record_type;
				uint16_t record_tp_off = offset_ + length_ - (sizeof(SlotRecord::record_length_) + sizeof(SlotRecord::record_type_));
				memcpy(&record_type, target + record_tp_off, sizeof(SlotRecord::record_type_));
				std::unique_ptr<SlotRecord> record;
				switch (record_type)
				{
				case SlotRecord::SlotRecordType::SuperRecord:
					record = std::make_unique<SuperSlotRecord>();
					break;
				case SlotRecord::SlotRecordType::CatalogRecord:
					record = std::make_unique<CatalogSlotRecord>();
					break;
				case SlotRecord::SlotRecordType::DatabaseRecord:
					record = std::make_unique<DatabaseSlotRecord>();
					break;
				case SlotRecord::SlotRecordType::TableMetaFileds:
					record = std::make_unique<TableMetaFiledsSlotRecord>();
					break;
				case SlotRecord::SlotRecordType::TableMetaData:
					record = std::make_unique<TableMetaDataSlotRecord>();
					break;
				case SlotRecord::SlotRecordType::TableDataRecord:
					{
					auto data_record = std::make_unique<TableDataSlotRecord>();
					data_record->fields_ = owner->data_fields_;
					record = std::move(data_record);
					}
					break;
				default:
					record.reset();
					break;
				}
				if (record) 
				{
					owner->slot_records_.emplace_back(std::move(record));
				}

			}
			return true;
		}
		return false;
	}

	bool Page::Serialize(char* target, SerializeDirection dir, Page* owner)
	{
		if (dir == SerializeDirection::ToTarget)
		{
			slot_dirs_.clear();
			head_.slot_count_ = 0;//槽目录序列化时会重新累加
			//写记录,写入新纪录的末尾
			last_offset_ = size;
			for (auto& slot_record : slot_records_)
			{
				slot_record->Serialize(target, dir, this);
			}
			//写槽目录
			last_offset_ = sizeof(PageHeader);
			for (auto& slot_dir : slot_dirs_)
			{
				slot_dir.Serialize(target, dir, this);
			}
			//写头
			last_offset_ = 0;
			head_.Serialize(target, dir, this);
			return true;
		}
		else if (dir == SerializeDirection::FromTarget)
		{
			//读头
			slot_records_.clear();
			last_offset_ = 0;
			head_.Serialize(target, dir, this);
			//读槽目录
			last_offset_ = sizeof(PageHeader);
			for (auto& slot_dir : slot_dirs_)
			{
				slot_dir.Serialize(target, dir, this);
			}
			//读记录-注意我们无法确定槽顺序和记录顺序一一对应,因为经过删除后,超路径可能已经改了多轮
			//读取新纪录的末尾
			last_offset_ = size;
			for (auto& slot_record : slot_records_)
			{
				slot_record->Serialize(target, dir, this);
			}
			return true;
		}
		return false;
	}


	bool Page::LoadMetaPage(uint32_t page_id)
	{
		head_.page_id_ = page_id;
		return DiskManager::Instance().ReadPage(*this);
	}

	bool Page::AppendSuperRecord(std::string version, std::string super_name, 
		std::string catalog_name, uint32_t catalog_page_id)
	{
		//修改页数据
		auto record = std::make_unique<SuperSlotRecord>();
		record->catalog_name_ = catalog_name;
		record->catalog_root_page_id_ = catalog_page_id;
		record->page_size_ = size;
		record->record_id_ = 0;

		record->super_name_ = super_name;
		record->version_ = version;

		record->record_id_ = slot_records_.size();
		record->record_type_ = SlotRecord::SlotRecordType::SuperRecord;
		record->record_length_ = 0;

		slot_records_.emplace_back(std::move(record));

		//序列化: 会更新页头和槽目录以及槽记录
		return DiskManager::Instance().WritePage(*this);
	}
	bool Page::AppendCatalogRecord(std::string database_name, uint32_t database_page_id)
	{
		//修改页数据
		auto record = std::make_unique<CatalogSlotRecord>();
		record->database_root_page_id_ = database_page_id;
		record->db_name_ = database_name;

		record->record_id_ = slot_records_.size();
		record->record_type_ = SlotRecord::SlotRecordType::CatalogRecord;
		record->record_length_ = 0;

		slot_records_.emplace_back(std::move(record));
		//序列化: 会更新页头和槽目录以及槽记录
		return DiskManager::Instance().WritePage(*this);
	}
	bool Page::AppendDatabaseRecord(std::string table_name, uint32_t table_page_id)
	{
		//修改页数据
		auto record = std::make_unique<DatabaseSlotRecord>();
		record->table_root_page_id_ = table_page_id;
		record->table_name_ = table_name;

		record->record_id_ = slot_records_.size();
		record->record_type_ = SlotRecord::SlotRecordType::DatabaseRecord;
		record->record_length_ = 0;

		slot_records_.emplace_back(std::move(record));
		//序列化: 会更新页头和槽目录以及槽记录
		return DiskManager::Instance().WritePage(*this);
	}

	bool Page::AppendTableMetaRecord(TableMetaFiledsSlotRecord& table_record)
	{
		//修改页数据
		table_record.record_id_ = slot_records_.size();
		table_record.record_type_ = SlotRecord::SlotRecordType::TableMetaFileds;
		table_record.record_length_ = 0;

		slot_records_.emplace_back(std::make_unique<TableMetaFiledsSlotRecord>(table_record));
		//序列化: 会更新页头和槽目录以及槽记录
		return DiskManager::Instance().WritePage(*this);
	}
	bool Page::AppendTableMetaRecords(std::vector<TableMetaFiledsSlotRecord>& table_records)
	{
		for(auto& table_record : table_records)
		{
			//修改页数据
			table_record.record_id_ = slot_records_.size();
			table_record.record_type_ = SlotRecord::SlotRecordType::TableMetaFileds;
			table_record.record_length_ = 0;

			slot_records_.emplace_back(std::make_unique<TableMetaFiledsSlotRecord>(table_record));
		}
		//序列化: 会更新页头和槽目录以及槽记录
		return DiskManager::Instance().WritePage(*this);
		return false;
	}
	bool Page::InsertTableMetaDataRecord(uint32_t meta_data_page_id)
	{
		//修改页数据
		TableMetaDataSlotRecord table_record;
		table_record.data_page_id_ = meta_data_page_id;

		table_record.record_id_ = slot_records_.size();
		table_record.record_type_ = SlotRecord::SlotRecordType::TableMetaData;
		table_record.record_length_ = 0;

		slot_records_.emplace_back(std::make_unique<TableMetaDataSlotRecord>(table_record));
		//序列化: 会更新页头和槽目录以及槽记录
		return DiskManager::Instance().WritePage(*this);
	}
	//bool Page::AppendSuperRecord(SuperSlotRecord& super_record)
	//{
	//	slot_records_.emplace_back(std::make_shared<SuperSlotRecord>(super_record));

	//槽目录项序列化后占 9 字节(offset+length+is_delete),记录占 record_length_ 字节
	bool Page::HasSpaceFor(uint32_t record_length) const
	{
		constexpr uint32_t slot_dir_size = sizeof(uint32_t) * 2 + sizeof(bool);
		uint64_t used = sizeof(PageHeader);
		for (const auto& r : slot_records_)
		{
			used += slot_dir_size + r->record_length_;
		}
		return used + slot_dir_size + record_length <= size;
	}

	bool Page::InsertTableDataRecord(TableDataSlotRecord& tb_data_record)
	{
		std::vector<uint8_t> data;
		if (!tb_data_record.Encode(data)) return false;
		constexpr uint32_t head_size = sizeof(uint16_t) + sizeof(uint32_t) + sizeof(SlotRecord::SlotRecordType);
		const size_t length = head_size + data.size();
		if (length > std::numeric_limits<uint16_t>::max() || !HasSpaceFor(static_cast<uint32_t>(length))) return false;

		uint32_t next_id = 0;
		for (const auto& r : slot_records_)
		{
			if (r->record_id_ >= next_id) next_id = r->record_id_ + 1;
		}
		tb_data_record.record_id_ = next_id;
		tb_data_record.record_type_ = SlotRecord::SlotRecordType::TableDataRecord;
		tb_data_record.record_length_ = static_cast<uint16_t>(length);
		tb_data_record.fields_ = data_fields_;

		slot_records_.emplace_back(std::make_unique<TableDataSlotRecord>(tb_data_record));
		if (DiskManager::Instance().WritePage(*this)) return true;
		slot_records_.pop_back();
		return false;
	}

	bool Page::UpdateTableDataRecord(TableDataSlotRecord& tb_data_record)
	{
		for (auto& r : slot_records_)
		{
			auto* old_rec = dynamic_cast<TableDataSlotRecord*>(r.get());
			if (!old_rec || old_rec->record_id_ != tb_data_record.record_id_) continue;

			std::vector<uint8_t> data;
			if (!tb_data_record.Encode(data)) return false;
			constexpr uint32_t head_size = sizeof(uint16_t) + sizeof(uint32_t) + sizeof(SlotRecord::SlotRecordType);
			const size_t length = head_size + data.size();

			const auto backup = old_rec->values_;
			const auto backup_len = old_rec->record_length_;
			old_rec->record_length_ = 0;//旧记录占用的空间可被复用
			if (length <= std::numeric_limits<uint16_t>::max() && HasSpaceFor(static_cast<uint32_t>(length)))
			{
				old_rec->values_ = tb_data_record.values_;
				old_rec->record_length_ = static_cast<uint16_t>(length);
				if (DiskManager::Instance().WritePage(*this)) return true;
			}
			old_rec->values_ = backup;
			old_rec->record_length_ = backup_len;
			return false;
		}
		return false;
	}

	bool Page::DeleteTableDataRecord(uint32_t record_id)
	{
		for (auto it = slot_records_.begin(); it != slot_records_.end(); ++it)
		{
			if (!dynamic_cast<TableDataSlotRecord*>(it->get()) || (*it)->record_id_ != record_id) continue;
			//落盘时槽目录由存活记录重建,因此摘除记录即为删除
			auto removed = std::move(*it);
			it = slot_records_.erase(it);
			if (DiskManager::Instance().WritePage(*this)) return true;
			slot_records_.insert(it, std::move(removed));
			return false;
		}
		return false;
	}

	const TableDataSlotRecord* Page::SelectTableDataRecord(uint32_t record_id) const
	{
		for (const auto& r : slot_records_)
		{
			auto* rec = dynamic_cast<const TableDataSlotRecord*>(r.get());
			if (rec && rec->record_id_ == record_id) return rec;
		}
		return nullptr;
	}

	//	return DiskManager::Instance().WritePage(*this);
	//	return true;
	//}
	uint32_t Page::Create(PageType type)
	{
		//修改页对象
		head_.page_id_ = DiskManager::Instance().page_allocater.AllocatePageId();
		head_.page_type_ = type;
		head_.slot_count_ = 0;
		head_.slot_end_ = sizeof(PageHeader);
		head_.upper_ = size;

		slot_dirs_.clear();
		slot_records_.clear();
		//持久化
		DiskManager::Instance().WritePage(*this);
		return head_.page_id_;
	}
	bool Page::ResetPage()
	{
		//修改页对象
		head_.slot_count_ = 0;
		head_.slot_end_ = sizeof(PageHeader);
		head_.upper_ = size;

		slot_dirs_.clear();
		slot_records_.clear();
		//持久化
		return DiskManager::Instance().WritePage(*this);
	}
	//end mini_db
}

#endif