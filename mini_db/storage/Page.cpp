#include "pch.h"
#include "Page.h"
#include "DiskManager.h"

namespace mini_db
{

	uint32_t Page::size;

	Page::Page(): target_(DiskManager::Instance().page_buffer_)
	{
		last_offset_ = 0;

		head_.page_id_ = InvalidPageId;
		head_.page_type_ = PageType::Free;
		head_.slot_count_ = 0;
		head_.slot_end_ = sizeof(PageHeader);
		head_.upper_ = size;

	}

	uint32_t Page::AllocatePage(PageType type)
	{
		//修改页对象
		head_.page_id_ = DiskManager::Instance().page_allocater.AllocatePageId();
		head_.page_type_ = type;
		head_.slot_count_ = 0;
		head_.slot_end_ = sizeof(PageHeader);
		head_.upper_ = size;

		slot_dirs_.clear();
		//持久化
		DiskManager::Instance().WritePage(*this);
		return head_.page_id_;
	}
	uint32_t Page::InsertRecord(SlotRecord record)
	{
		uint16_t space_size = head_.upper_ - head_.slot_end_;
		if (record.len_ + sizeof(SlotDir) <= space_size)
		{
			head_.slot_count_++;
			head_.slot_end_ += sizeof(SlotDir);
			head_.upper_ -= record.len_;

			auto& new_dir = slot_dirs_.emplace_back(head_.upper_, record.len_);
			new_dir.record_ = std::make_unique<SlotRecord>(record);
			return new_dir.record_->id_;
		}
		else {
			//allocate page
		}
		return InvalidSlotId;
	}

	bool Page::InsertRecords(std::vector<SlotRecord> records)
	{
		return false;
	}

	bool Page::UpdateRecord(SlotRecord record)
	{
		return false;
	}

	bool Page::DeleteRecord(uint32_t record_id)
	{
		return false;
	}

	Page::SlotRecord Page::SelectRecordById(uint32_t record_id)
	{
		return SlotRecord();
	}
	void Page::ForEach(const std::function<void(const SlotRecord&)>& fn) const
	{
		for (const auto& dir : slot_dirs_)
		{
			const SlotRecord* record = dynamic_cast<const SlotRecord*>(dir.record_.get());
			if (record) fn(*record);
		}
	}
	const Page::PageHeader& Page::Header()
	{
		return  head_;
	}
	bool Page::Serialize(SerializeDirection dir, uint32_t page_id)
	{
		if (dir == SerializeDirection::ToDisk)
		{
			//写头
			char* ptr = target_;
			memcpy(ptr, &head_.page_id_, sizeof(head_.page_id_)); ptr += sizeof(head_.page_id_);
			memcpy(ptr, &head_.page_type_, sizeof(head_.page_type_)); ptr += sizeof(head_.page_type_);
			memcpy(ptr, &head_.slot_count_, sizeof(head_.slot_count_)); ptr += sizeof(head_.slot_count_);
			memcpy(ptr, &head_.slot_end_, sizeof(head_.slot_end_)); ptr += sizeof(head_.slot_end_);
			memcpy(ptr, &head_.upper_, sizeof(head_.upper_)); ptr += sizeof(head_.upper_);
			//写槽目录和记录项
			ptr = target_ + sizeof(PageHeader);
			for (int i = 0; i < head_.slot_count_; i++)
			{
				memcpy(ptr, &slot_dirs_[i].offset_, sizeof(slot_dirs_[i].offset_)); ptr += sizeof(slot_dirs_[i].offset_);
				memcpy(ptr, &slot_dirs_[i].length_, sizeof(slot_dirs_[i].length_)); ptr += sizeof(slot_dirs_[i].length_);
				memcpy(ptr, &slot_dirs_[i].is_delete_, sizeof(slot_dirs_[i].is_delete_)); ptr += sizeof(slot_dirs_[i].is_delete_);
				//对应数据
				memcpy(target_ + slot_dirs_[i].offset_, slot_dirs_[i].record_->data_, slot_dirs_[i].record_->len_);
			}

			DiskManager::Instance().WritePage(*this);
			return true;
		}
		else if (dir == SerializeDirection::FromDisk)
		{
			head_.page_id_ = page_id;
			DiskManager::Instance().ReadPage(*this);
			//读头
			char* ptr = target_;
			memcpy(&head_.page_id_, ptr, sizeof(head_.page_id_)); ptr += sizeof(head_.page_id_);
			memcpy(&head_.page_type_, ptr, sizeof(head_.page_type_)); ptr += sizeof(head_.page_type_);
			memcpy(&head_.slot_count_, ptr, sizeof(head_.slot_count_)); ptr += sizeof(head_.slot_count_);
			memcpy(&head_.slot_end_, ptr, sizeof(head_.slot_end_)); ptr += sizeof(head_.slot_end_);
			memcpy(&head_.upper_, ptr, sizeof(head_.upper_)); ptr += sizeof(head_.upper_);
			//读槽目录和记录项
			ptr = target_ + sizeof(PageHeader);
			for (int i = 0; i < head_.slot_count_; i++)
			{
				auto& new_dir = slot_dirs_.emplace_back();
				memcpy(&new_dir.offset_, ptr, sizeof(new_dir.offset_)); ptr += sizeof(new_dir.offset_);
				memcpy(&new_dir.length_, ptr, sizeof(new_dir.length_)); ptr += sizeof(new_dir.length_);
				memcpy(&new_dir.is_delete_, ptr, sizeof(new_dir.is_delete_)); ptr += sizeof(new_dir.is_delete_);
				
				if (!new_dir.is_delete_)
				{
					new_dir.record_ = std::make_unique<SlotRecord>(new char[new_dir.length_], new_dir.length_);
					ptr = target_ + new_dir.offset_;
					memcpy(new_dir.record_->data_, ptr, new_dir.record_->len_);
				}
			}
		}
		return false;
	}

}
