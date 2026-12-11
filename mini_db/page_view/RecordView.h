#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <memory>
#include <variant>
#include "../common/pch.h"
#include "../storage/Page.h"

namespace mini_db {

	class Page;
	struct TableMetaFiledsSlotRecord;

	struct RecordView
	{
		uint16_t record_length_;
		uint32_t record_id_;
		Page::RecordType record_type_;

		virtual bool Encode(Page::SlotRecord& page_record)const = 0;
		virtual bool Decode(const Page::SlotRecord& page_record) = 0;

	};

	//NULL 用 monostate 表示; Char64/Blob 用 std::string
	using Value = std::variant<std::monostate, bool, int32_t, int64_t, float, double, std::string>;

	//表数据记录的映射对象: 持有各字段值, 编解码依据 fields_(表结构字段列表)
	//磁盘布局: [NULL位图][定长字段...][变长(Char64/Blob): uint16长度+内容...]
	struct TableDataRecord : public RecordView
	{
		using Fields = std::vector<std::unique_ptr<TableMetaFiledsSlotRecord>>;
		const Fields* fields_ = nullptr;	//不拥有, 由 TableData/Page 注入
		std::vector<Value> values_;		//与 fields_ 一一对应

		bool Encode(Page::SlotRecord& page_record)const;
		bool Decode(const Page::SlotRecord& page_record);
	};
	struct TableSchemaDataRecord : public RecordView
	{
		uint32_t data_page_id_;

		bool Encode(Page::SlotRecord& page_record)const;
		bool Decode(const Page::SlotRecord& page_record);
	};
	// 表元数据总览（只放入口，不放约束细节）
	struct TableSchemaFiledRecord : public RecordView
	{
		uint16_t field_name_len_;
		std::string field_name_;
		DataType data_type_;
		uint32_t capacity_;
		uint8_t order_;
		bool nullable_;
		uint32_t flag_; // 精度/scale等扩展位
		char desc_[128];

		bool Encode(Page::SlotRecord& page_record)const;
		bool Decode(const Page::SlotRecord& page_record);
	};

	// database -> table_root_page_id 映射
	struct DatabaseRecord : public RecordView
	{
		uint16_t table_name_len_;
		std::string table_name_;
		uint32_t table_root_page_id_;

		bool Encode(Page::SlotRecord& page_record)const;
		bool Decode(const Page::SlotRecord& page_record);
	};

	// catalog -> database_root_page_id 映射
	struct CatalogRecord : public RecordView
	{
		uint16_t db_name_len_;
		std::string db_name_;
		uint32_t database_root_page_id_;

		bool Encode(Page::SlotRecord& page_record)const;
		bool Decode(const Page::SlotRecord& page_record);
	};

	// super -> catalog_root_page_id
	struct SuperRecord : public RecordView
	{
		uint16_t super_name_len_;
		std::string super_name_;
		uint16_t version_len_;
		std::string version_;
		uint16_t page_size_;

		uint32_t catalog_root_page_id_;
		uint16_t catalog_name_len_;
		std::string catalog_name_;

		bool Encode(Page::SlotRecord& page_record)const;
		bool Decode(const Page::SlotRecord& page_record);
		
	};

}
