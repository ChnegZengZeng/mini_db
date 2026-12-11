#include "pch.h"
#include "RecordView.h"
#include "Page.h"
namespace mini_db
{

	bool IndexSlotRecord::Serialize(char* target, SerializeDirection dir, Page* owner)
	{
		do
		{
			return true;
		} while (true);
		return false;
	}

	bool PrimaryKeySlotRecord::Serialize(char* target, SerializeDirection dir, Page* owner)
	{
		do
		{
			return true;
		} while (true);
		return false;
	}
	bool ForeignKeySlotRecord::Serialize(char* target, SerializeDirection dir, Page* owner)
	{
		do
		{
			return true;
		} while (true);
		return false;
	}
	bool UniqueSlotRecord::Serialize(char* target, SerializeDirection dir, Page* owner)
	{
		do
		{
			return true;
		} while (true);
		return false;
	}
	bool FieldSlotRecord::Serialize(char* target, SerializeDirection dir, Page* owner)
	{
		do
		{
			return true;
		} while (true);
		return false;
	}
//表数据页
namespace
{
	bool IsVarLen(DataType t) { return t == DataType::Char64 || t == DataType::Blob; }
	size_t MaxVarLen(const TableMetaFiledsSlotRecord& d)
	{
		if (d.data_type_ == DataType::Char64) return 64;
		return d.capacity_ ? d.capacity_ : std::numeric_limits<uint16_t>::max();
	}
}

bool TableDataSlotRecord::Encode(std::vector<uint8_t>& out) const
{
	if (!fields_ || values_.size() != fields_->size()) return false;
	const auto& defs = *fields_;
	const size_t n = defs.size();
	out.assign((n + 7) / 8, 0);
	auto put = [&](const void* p, size_t len) {
		auto b = static_cast<const uint8_t*>(p);
		out.insert(out.end(), b, b + len);
	};
	auto is_null = [&](size_t i) { return std::holds_alternative<std::monostate>(values_[i]); };
	for (size_t i = 0; i < n; ++i)
	{
		if (!is_null(i)) continue;
		if (!defs[i]->nullable_) return false;
		out[i / 8] |= static_cast<uint8_t>(1 << (i % 8));
	}
	try
	{
		for (size_t i = 0; i < n; ++i)
		{
			if (is_null(i) || IsVarLen(defs[i]->data_type_)) continue;
			const auto& v = values_[i];
			switch (defs[i]->data_type_)
			{
			case DataType::Boolean: { uint8_t b = std::get<bool>(v) ? 1 : 0; put(&b, 1); break; }
			case DataType::Int32:   put(&std::get<int32_t>(v), 4); break;
			case DataType::Int64:   put(&std::get<int64_t>(v), 8); break;
			case DataType::Float:   put(&std::get<float>(v), 4); break;
			case DataType::Double:  put(&std::get<double>(v), 8); break;
			default: return false;
			}
		}
		for (size_t i = 0; i < n; ++i)
		{
			if (is_null(i) || !IsVarLen(defs[i]->data_type_)) continue;
			const auto& s = std::get<std::string>(values_[i]);
			if (s.size() > MaxVarLen(*defs[i])) return false;
			uint16_t len = static_cast<uint16_t>(s.size());
			put(&len, 2);
			put(s.data(), len);
		}
	}
	catch (const std::bad_variant_access&) { return false; }
	return true;
}

bool TableDataSlotRecord::Decode(const uint8_t* data, size_t len)
{
	if (!fields_) return false;
	const auto& defs = *fields_;
	const size_t n = defs.size();
	size_t pos = (n + 7) / 8;
	if (len < pos) return false;
	values_.assign(n, Value{});
	auto is_null = [&](size_t i) { return (data[i / 8] >> (i % 8)) & 1; };
	auto read = [&](void* dst, size_t sz) {
		if (pos + sz > len) return false;
		memcpy(dst, data + pos, sz); pos += sz; return true;
	};
	for (size_t i = 0; i < n; ++i)
	{
		if (is_null(i) || IsVarLen(defs[i]->data_type_)) continue;
		switch (defs[i]->data_type_)
		{
		case DataType::Boolean: { uint8_t b; if (!read(&b, 1)) return false; values_[i] = (b != 0); break; }
		case DataType::Int32:   { int32_t v; if (!read(&v, 4)) return false; values_[i] = v; break; }
		case DataType::Int64:   { int64_t v; if (!read(&v, 8)) return false; values_[i] = v; break; }
		case DataType::Float:   { float v;   if (!read(&v, 4)) return false; values_[i] = v; break; }
		case DataType::Double:  { double v;  if (!read(&v, 8)) return false; values_[i] = v; break; }
		default: return false;
		}
	}
	for (size_t i = 0; i < n; ++i)
	{
		if (is_null(i) || !IsVarLen(defs[i]->data_type_)) continue;
		uint16_t l;
		if (!read(&l, 2) || pos + l > len) return false;
		values_[i] = std::string(reinterpret_cast<const char*>(data + pos), l);
		pos += l;
	}
	return true;
}
bool TableMetaDataSlotRecord::Serialize(char* target, SerializeDirection dir, Page* owner)
{
	if (dir == SerializeDirection::ToTarget)
	{
		//记录长度
		record_length_ = sizeof(record_length_) + sizeof(record_id_) + sizeof(record_type_) +
			sizeof(data_page_id_);
		//更新访问偏移
		owner->last_offset_ -= record_length_;

		//开始序列化
		auto* ptr = target + owner->last_offset_;

		memcpy(ptr, &data_page_id_, sizeof(data_page_id_)); ptr += sizeof(data_page_id_);

		memcpy(ptr, &record_id_, sizeof(record_id_)); ptr += sizeof(record_id_);
		memcpy(ptr, &record_type_, sizeof(record_type_)); ptr += sizeof(record_type_);
		memcpy(ptr, &record_length_, sizeof(record_length_)); ptr += sizeof(record_length_);
		//序列化成功,更新数据边界.
		owner->head_.upper_ = owner->last_offset_;
		//插入一条记录,槽目录增加一项,但不修改槽目录头信息,只有确实序列化了槽目录,才更新相关头信息
		Page::SlotDir dir{ owner->head_.upper_, record_length_, false };//序列化时的记录起始offset
		owner->slot_dirs_.emplace_back(dir);//槽记录一律在此自动计算
		return true;
	}
	else if (dir == SerializeDirection::FromTarget)
	{
		//获取长度
		memcpy(&record_length_, target + owner->last_offset_ - sizeof(record_length_), sizeof(record_length_));

		//更新访问偏移到记录开始
		owner->last_offset_ -= record_length_;

		//获取读取位置
		auto* ptr = target + owner->last_offset_;

		memcpy(&data_page_id_, ptr, sizeof(data_page_id_)); ptr += sizeof(data_page_id_);

		memcpy(&record_id_, ptr, sizeof(record_id_)); ptr += sizeof(record_id_);
		memcpy(&record_type_, ptr, sizeof(record_type_)); ptr += sizeof(record_type_);
		memcpy(&record_length_, ptr, sizeof(record_length_)); ptr += sizeof(record_length_);

		return true;
	}
	return false;
}
//布局(与 TableMetaFiledsSlotRecord 一致，从页尾向前写): [字段编码][record_id][record_type][record_length]
bool TableDataSlotRecord::Serialize(char* target, SerializeDirection dir, Page* owner)
{
	constexpr size_t head_size = sizeof(record_length_) + sizeof(record_id_) + sizeof(record_type_);
	if (dir == SerializeDirection::ToTarget)
	{
		std::vector<uint8_t> data;
		if (!Encode(data) || head_size + data.size() > std::numeric_limits<uint16_t>::max()) return false;
		record_length_ = static_cast<uint16_t>(head_size + data.size());
		owner->last_offset_ -= record_length_;

		auto* ptr = target + owner->last_offset_;
		if (!data.empty()) memcpy(ptr, data.data(), data.size());
		ptr += data.size();

		memcpy(ptr, &record_id_, sizeof(record_id_)); ptr += sizeof(record_id_);
		memcpy(ptr, &record_type_, sizeof(record_type_)); ptr += sizeof(record_type_);
		memcpy(ptr, &record_length_, sizeof(record_length_));

		owner->head_.upper_ = owner->last_offset_;
		Page::SlotDir slot_dir{ owner->head_.upper_, record_length_, false };
		owner->slot_dirs_.emplace_back(slot_dir);
		return true;
	}
	else if (dir == SerializeDirection::FromTarget)
	{
		memcpy(&record_length_, target + owner->last_offset_ - sizeof(record_length_), sizeof(record_length_));
		if (record_length_ < head_size) return false;
		owner->last_offset_ -= record_length_;

		auto* ptr = target + owner->last_offset_;
		const size_t data_len = record_length_ - head_size;
		if (!Decode(reinterpret_cast<const uint8_t*>(ptr), data_len)) return false;
		ptr += data_len;
		memcpy(&record_id_, ptr, sizeof(record_id_)); ptr += sizeof(record_id_);
		memcpy(&record_type_, ptr, sizeof(record_type_));
		return true;
	}
	return false;
}

//表元数据记录-每条记录都是一个字段
bool TableMetaFiledsSlotRecord::Serialize(char* target, SerializeDirection dir, Page* owner)
{
	if (dir == SerializeDirection::ToTarget)
	{
		//记录长度
		record_length_ = sizeof(record_length_) + sizeof(record_id_) + sizeof(record_type_) +
			sizeof(field_name_len_) + field_name_.size() + sizeof(data_type_)
			+ sizeof(capacity_) + sizeof(order_)
			+ sizeof(nullable_) +sizeof(flag_) +sizeof(desc_);
		//更新访问偏移
		owner->last_offset_ -= record_length_;

		//开始序列化
		auto* ptr = target + owner->last_offset_;

		field_name_len_ = field_name_.size();
		memcpy(ptr, &field_name_len_, sizeof(field_name_len_)); ptr += sizeof(field_name_len_);
		memcpy(ptr, field_name_.data(), field_name_len_); ptr += field_name_len_;
		memcpy(ptr, &data_type_, sizeof(data_type_)); ptr += sizeof(data_type_);
		memcpy(ptr, &capacity_, sizeof(capacity_)); ptr += sizeof(capacity_);
		memcpy(ptr, &order_, sizeof(order_)); ptr += sizeof(order_);
		memcpy(ptr, &nullable_, sizeof(nullable_)); ptr += sizeof(nullable_);
		memcpy(ptr, &flag_, sizeof(flag_)); ptr += sizeof(flag_);
		memcpy(ptr, desc_, sizeof(desc_)); ptr += sizeof(desc_);

		memcpy(ptr, &record_id_, sizeof(record_id_)); ptr += sizeof(record_id_);
		memcpy(ptr, &record_type_, sizeof(record_type_)); ptr += sizeof(record_type_);
		memcpy(ptr, &record_length_, sizeof(record_length_)); ptr += sizeof(record_length_);
		//序列化成功,更新数据边界.
		owner->head_.upper_ = owner->last_offset_;
		//插入一条记录,槽目录增加一项,但不修改槽目录头信息,只有确实序列化了槽目录,才更新相关头信息
		Page::SlotDir dir{ owner->head_.upper_, record_length_, false };//序列化时的记录起始offset
		owner->slot_dirs_.emplace_back(dir);//槽记录一律在此自动计算
		return true;
	}
	else if (dir == SerializeDirection::FromTarget)
	{
		//获取长度
		memcpy(&record_length_, target + owner->last_offset_ - sizeof(record_length_), sizeof(record_length_));

		//更新访问偏移到记录开始
		owner->last_offset_ -= record_length_;

		//获取读取位置
		auto* ptr = target + owner->last_offset_;

		memcpy(&field_name_len_, ptr, sizeof(field_name_len_)); ptr += sizeof(field_name_len_);
		field_name_.resize(field_name_len_);
		memcpy(field_name_.data(), ptr, field_name_len_); ptr += field_name_len_;

		memcpy(&data_type_, ptr, sizeof(data_type_)); ptr += sizeof(data_type_);
		memcpy(&capacity_, ptr, sizeof(capacity_)); ptr += sizeof(capacity_);
		memcpy(&order_, ptr, sizeof(order_)); ptr += sizeof(order_);
		memcpy(&nullable_, ptr, sizeof(nullable_)); ptr += sizeof(nullable_);
		memcpy(&flag_, ptr, sizeof(flag_)); ptr += sizeof(flag_);
		memcpy(desc_, ptr, sizeof(desc_)); ptr += sizeof(desc_);

		memcpy(&record_id_, ptr, sizeof(record_id_)); ptr += sizeof(record_id_);
		memcpy(&record_type_, ptr, sizeof(record_type_)); ptr += sizeof(record_type_);
		memcpy(&record_length_, ptr, sizeof(record_length_)); ptr += sizeof(record_length_);

		return true;
	}
	return false;
}
//保存表记录
bool DatabaseSlotRecord::Serialize(char* target, SerializeDirection dir, Page* owner)

{
	if (dir == SerializeDirection::ToTarget)
	{
		//记录长度
		record_length_ = sizeof(record_length_) + sizeof(record_id_) + sizeof(record_type_) +
			sizeof(table_name_len_) + table_name_.size() + sizeof(table_root_page_id_);
		//更新访问偏移
		owner->last_offset_ -= record_length_;

		//开始序列化
		auto* ptr = target + owner->last_offset_;

		table_name_len_ = table_name_.size();
		memcpy(ptr, &table_name_len_, sizeof(table_name_len_)); ptr += sizeof(table_name_len_);
		memcpy(ptr, table_name_.data(), table_name_len_); ptr += table_name_len_;
		memcpy(ptr, &table_root_page_id_, sizeof(table_root_page_id_)); ptr += sizeof(table_root_page_id_);

		memcpy(ptr, &record_id_, sizeof(record_id_)); ptr += sizeof(record_id_);
		memcpy(ptr, &record_type_, sizeof(record_type_)); ptr += sizeof(record_type_);
		memcpy(ptr, &record_length_, sizeof(record_length_)); ptr += sizeof(record_length_);
		//序列化成功,更新数据边界.
		owner->head_.upper_ = owner->last_offset_;
		//插入一条记录,槽目录增加一项,但不修改槽目录头信息,只有确实序列化了槽目录,才更新相关头信息
		Page::SlotDir dir{ owner->head_.upper_, record_length_, false };//序列化时的记录起始offset
		owner->slot_dirs_.emplace_back(dir);//槽记录一律在此自动计算
		return true;
	}
	else if (dir == SerializeDirection::FromTarget)
	{
		//获取长度
		memcpy(&record_length_, target + owner->last_offset_ - sizeof(record_length_), sizeof(record_length_));

		//更新访问偏移到记录开始
		owner->last_offset_ -= record_length_;

		//获取读取位置
		auto* ptr = target + owner->last_offset_;

		memcpy(&table_name_len_, ptr, sizeof(table_name_len_)); ptr += sizeof(table_name_len_);
		table_name_.resize(table_name_len_);
		memcpy(table_name_.data(), ptr, table_name_len_); ptr += table_name_len_;
		memcpy(&table_root_page_id_, ptr, sizeof(table_root_page_id_)); ptr += sizeof(table_root_page_id_);

		memcpy(&record_id_, ptr, sizeof(record_id_)); ptr += sizeof(record_id_);
		memcpy(&record_type_, ptr, sizeof(record_type_)); ptr += sizeof(record_type_);
		memcpy(&record_length_, ptr, sizeof(record_length_)); ptr += sizeof(record_length_);

		return true;
	}
	return false;
}

//保存数据库记录
bool CatalogSlotRecord::Serialize(char* target, SerializeDirection dir, Page* owner)
{
	if (dir == SerializeDirection::ToTarget)
	{

	}
	else if (dir == SerializeDirection::FromTarget)
	{

	}
	return false;

}

bool TableDataRecord::Encode(Page::SlotRecord& page_record)const
{

}
bool TableDataRecord::Decode(const Page::SlotRecord& page_record)
{

}

bool TableSchemaDataRecord::Encode(Page::SlotRecord& page_record)const
{

}
bool TableSchemaDataRecord::Decode(const Page::SlotRecord& page_record)
{

}

bool TableSchemaFiledRecord::Encode(Page::SlotRecord& page_record)const
{

}
bool TableSchemaFiledRecord::Decode(const Page::SlotRecord& page_record)
{

}


bool DatabaseRecord::Encode(Page::SlotRecord& page_record)const
{

}
bool DatabaseRecord::Decode(const Page::SlotRecord& page_record)
{

}

bool CatalogRecord::Encode(Page::SlotRecord& page_record)const
{
	//记录长度
	record_length_ = sizeof(record_length_) + sizeof(record_id_) + sizeof(record_type_) +
		sizeof(db_name_len_) + db_name_.size() + sizeof(database_root_page_id_);

	page_record.data_ = new char[record_length_] {};
	page_record.len_ = record_length_;
	page_record.id_ = InvalidPageId;
	page_record.type_ = Page::RecordType::CatalogMeta;

	//开始序列化
	auto* ptr = page_record.data_;

	db_name_len_ = db_name_.size();
	memcpy(ptr, &db_name_len_, sizeof(db_name_len_)); ptr += sizeof(db_name_len_);
	memcpy(ptr, db_name_.data(), db_name_len_); ptr += db_name_len_;
	memcpy(ptr, &database_root_page_id_, sizeof(database_root_page_id_)); ptr += sizeof(database_root_page_id_);

	memcpy(ptr, &record_id_, sizeof(record_id_)); ptr += sizeof(record_id_);
	memcpy(ptr, &record_type_, sizeof(record_type_)); ptr += sizeof(record_type_);
	memcpy(ptr, &record_length_, sizeof(record_length_)); ptr += sizeof(record_length_);
	return true;
}
bool CatalogRecord::Decode(const Page::SlotRecord& page_record)
{
	//获取读取位置
	auto* ptr = page_record.data_;

	memcpy(&db_name_len_, ptr, sizeof(db_name_len_)); ptr += sizeof(db_name_len_);
	db_name_.resize(db_name_len_);
	memcpy(db_name_.data(), ptr, db_name_len_); ptr += db_name_len_;
	memcpy(&database_root_page_id_, ptr, sizeof(database_root_page_id_)); ptr += sizeof(database_root_page_id_);

	memcpy(&record_id_, ptr, sizeof(record_id_)); ptr += sizeof(record_id_);
	memcpy(&record_type_, ptr, sizeof(record_type_)); ptr += sizeof(record_type_);
	memcpy(&record_length_, ptr, sizeof(record_length_)); ptr += sizeof(record_length_);

	return true;
}

bool SuperRecord::Encode(Page::SlotRecord& page_record)const
{
	//计算长度
	record_length_ = sizeof(super_name_len_) + super_name_.size()//7
		+ sizeof(page_size_)//2
		+ sizeof(version_len_) + version_.size()
		+ sizeof(record_type_)//2
		+ sizeof(record_id_)//4
		+ sizeof(catalog_root_page_id_)//4
		+ sizeof(catalog_name_len_) + catalog_name_.size()
		+ sizeof(record_length_);//2

	page_record.data_ = new char[record_length_] {};
	page_record.len_ = record_length_;
	page_record.id_ = InvalidPageId;
	page_record.type_ = Page::RecordType::SuperMeta;

	//新的数据边界
	auto* ptr = page_record.data_;

	super_name_len_ = super_name_.size();
	memcpy(ptr, &super_name_len_, sizeof(super_name_len_)); ptr += sizeof(super_name_len_);
	memcpy(ptr, super_name_.data(), super_name_.size()); ptr += super_name_.size();
	memcpy(ptr, &page_size_, sizeof(page_size_)); ptr += sizeof(page_size_);

	version_len_ = version_.size();
	memcpy(ptr, &version_len_, sizeof(version_len_)); ptr += sizeof(version_len_);
	memcpy(ptr, version_.data(), version_.size()); ptr += version_.size();

	memcpy(ptr, &catalog_root_page_id_, sizeof(catalog_root_page_id_)); ptr += sizeof(catalog_root_page_id_);

	catalog_name_len_ = catalog_name_.size();
	memcpy(ptr, &catalog_name_len_, sizeof(catalog_name_len_)); ptr += sizeof(catalog_name_len_);
	memcpy(ptr, catalog_name_.data(), catalog_name_.size()); ptr += catalog_name_.size();


	memcpy(ptr, &record_id_, sizeof(record_id_)); ptr += sizeof(record_id_);
	memcpy(ptr, &record_type_, sizeof(record_type_)); ptr += sizeof(record_type_);
	memcpy(ptr, &record_length_, sizeof(record_length_)); ptr += sizeof(record_length_);
	return true;
}

bool SuperRecord::Decode(const Page::SlotRecord& page_record)
{
	//获取读取位置
	auto* ptr = page_record.data_;

	memcpy(&super_name_len_, ptr, sizeof(super_name_len_)); ptr += sizeof(super_name_len_);

	super_name_.resize(super_name_len_);
	memcpy(super_name_.data(), ptr, super_name_len_); ptr += super_name_len_;

	memcpy(&page_size_, ptr, sizeof(page_size_)); ptr += sizeof(page_size_);
	memcpy(&version_len_, ptr, sizeof(version_len_)); ptr += sizeof(version_len_);
	version_.resize(version_len_);
	memcpy(version_.data(), ptr, version_len_); ptr += version_len_;



	memcpy(&catalog_root_page_id_, ptr, sizeof(catalog_root_page_id_)); ptr += sizeof(catalog_root_page_id_);
	memcpy(&catalog_name_len_, ptr, sizeof(catalog_name_len_)); ptr += sizeof(catalog_name_len_);
	catalog_name_.resize(catalog_name_len_);
	memcpy(catalog_name_.data(), ptr, catalog_name_len_); ptr += catalog_name_len_;

	memcpy(&record_id_, ptr, sizeof(record_id_)); ptr += sizeof(record_id_);
	memcpy(&record_type_, ptr, sizeof(record_type_)); ptr += sizeof(record_type_);
	memcpy(&record_length_, ptr, sizeof(record_length_)); ptr += sizeof(record_length_);

	return true;
}

}


