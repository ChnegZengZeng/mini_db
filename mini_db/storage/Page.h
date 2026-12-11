#pragma once
#include <functional>

namespace mini_db
{
	/*
	页头 | 槽位目录（每项记录偏移、长度等）| 空闲空间 [lower, upper)| 记录数据
	内存结构和磁盘结构不一样
	*/
	struct Page
	{
		friend class DiskManager;
		enum class PageType : uint32_t
		{
			Super,
			Catalog,
			Database,
			TableSchema,
			TableData,
			Free
		};
		//header
		struct PageHeader
		{
			uint32_t page_id_;
			PageType page_type_;

			uint32_t slot_count_;//槽位数目
			uint32_t slot_end_;//槽目录末尾
			uint32_t upper_;//记录数据区的起始边界

		};
		enum class RecordType : uint16_t
		{
			SuperRecord,
			CatalogRecord,
			DatabaseRecord,
			TableSchemaFiledRecord,
			TableSchemaDataPageRecord,
			TableDataRecord,
		};
		//结构无关的字节串
		struct SlotRecord
		{
			uint32_t id_;
			RecordType type_;
			char* data_;
			uint32_t len_;
		};
		struct SlotDir
		{
			uint32_t offset_;//槽记录的偏移
			uint32_t length_;//槽记录长度
			bool is_delete_;
			std::unique_ptr<SlotRecord> record_;
		};

	public:
		static uint32_t size;
	private:
		PageHeader head_;//用于计算长度,剩余空间等。
		std::vector<SlotDir> slot_dirs_;//用于检索记录

		char* target_;
		uint32_t last_offset_;//通用页偏移
	public:
		void Config(uint32_t page_size) { size = page_size; }
		Page();
		uint32_t AllocatePage(PageType type);
		//磁盘页<->对象页
		bool Serialize(SerializeDirection dir, uint32_t page_id= InvalidPageId);
		uint32_t InsertRecord(SlotRecord record);
		bool InsertRecords(std::vector<SlotRecord> records);
		bool UpdateRecord(SlotRecord record);
		bool DeleteRecord(uint32_t record_id);
		SlotRecord SelectRecordById(uint32_t record_id);
		void ForEach(const std::function<void(const SlotRecord&)>& fn) const;
		const PageHeader& Header();
	};

	//#end mini_db
}



