#include "pch.h"
#include "TableDataView.h"
#include "RecordView.h"

namespace mini_db
{
	namespace
	{
		bool TypeMatch(DataType t, const Value& v)
		{
			switch (t)
			{
			case DataType::Boolean: return std::holds_alternative<bool>(v);
			case DataType::Int32:   return std::holds_alternative<int32_t>(v);
			case DataType::Int64:   return std::holds_alternative<int64_t>(v);
			case DataType::Float:   return std::holds_alternative<float>(v);
			case DataType::Double:  return std::holds_alternative<double>(v);
			case DataType::Char64:
			case DataType::Blob:    return std::holds_alternative<std::string>(v);
			}
			return false;
		}
	}

	bool TableDataView::Record::Set(size_t idx, Value v)
	{
		const auto& defs = meta_->Fileds();
		if (idx >= defs.size()) return false;
		const auto& d = *defs[idx];
		if (std::holds_alternative<std::monostate>(v))
		{
			if (!d.nullable_) return false;
		}
		else
		{
			if (!TypeMatch(d.data_type_, v)) return false;
			if (d.data_type_ == DataType::Char64 && std::get<std::string>(v).size() > 64) return false;
			if (d.data_type_ == DataType::Blob && d.capacity_ && std::get<std::string>(v).size() > d.capacity_) return false;
		}
		values_[idx] = std::move(v);
		return true;
	}

	TableDataSlotRecord TableDataView::ToSlotRecord(const Record& rec) const
	{
		TableDataSlotRecord slot;
		slot.fields_ = &meta_->Fileds();
		slot.values_ = rec.values_;
		return slot;
	}

	TableDataView::Record TableDataView::FromSlotRecord(const TableSchemaView* meta, const TableDataSlotRecord& slot)
	{
		Record rec(meta);
		rec.values_ = slot.values_;
		return rec;
	}

	bool TableDataView::Decode()
	{
		page_id_ = page_frame_->Header().page_id_;
		
		auto proc_record = [this](const Page::SlotRecord& page_record)
		{
				auto& data = datas_.emplace_back();
				data->Decode(page_record);
		};

		return true;
	}
	//单条记录查询
	bool TableDataView::Query(uint32_t page_id, uint32_t record_id)
	{
		page_frame_ = std::make_unique<Page>();
		if (!page_frame_->Serialize(SerializeDirection::FromDisk, page_id))
		{
			page_frame_->AllocatePage(Page::PageType::TableData);
		}
		Decode();
	}

	std::optional<uint32_t> TableDataView::Insert(const TableDataRecord& rec)
	{
		//插入数据帧记录
		Page::SlotRecord page_record;
		rec.Encode(page_record);
		uint32_t record_id = page_frame_->InsertRecord(page_record);
		return record_id;
	}

	bool TableDataView::Update(const TableDataRecord& rec)
	{
		Page::SlotRecord page_record;
		rec.Encode(page_record);
		uint32_t record_id = page_frame_->UpdateRecord(page_record);
		return record_id;
	}

	bool TableDataView::Delete(uint32_t id)
	{
		return page_frame_->DeleteRecord(id);
	}

	std::optional<TableDataRecord> TableDataView::Select(uint32_t id) const
	{
		const auto& page_record = page_frame_->SelectRecordById(id);
		if (!page_record.data_ && page_record.len_ == 0 ) return std::nullopt;
		TableDataRecord data_record;
		data_record.Decode(page_record);
		return data_record;
	}

	void TableDataView::ForEach(const std::function<void(uint32_t, const Record&)>& fn) const
	{
		for (const auto& r : page_frame_->GetSlotRecords())
		{
			const auto* slot = dynamic_cast<const TableDataSlotRecord*>(r.get());
			if (slot) fn(slot->record_id_, FromSlotRecord(meta_, *slot));
		}
	}
}
