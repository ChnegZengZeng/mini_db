#if 0
#pragma once
#include "SlotRecord.h"
namespace mini_db
{
/*
页头 | 槽位目录（每项记录偏移、长度等）| 空闲空间 [lower, upper)| 记录数据
内存结构和磁盘结构不一样
*/
struct Page
{
	friend class SlotRecord;
	friend class TableMetaFiledsSlotRecord;
	friend class TableMetaDataSlotRecord;
	friend class TableDataSlotRecord;
	friend class DatabaseSlotRecord;
	friend class CatalogSlotRecord;
	friend class SuperSlotRecord;
	friend class DiskManager;
	enum class PageType : uint32_t
	{
		SuperMeta,
		CatlogMeta,
		DatabaseView,
		TableSchema,
		IndexeMeta,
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
		bool Serialize(char* target, SerializeDirection dir, Page* owner);
	};
	struct SlotDir
	{
		uint32_t offset_;//槽记录的偏移
		uint32_t length_;//槽记录长度
		bool is_delete_;
		bool Serialize(char* target, SerializeDirection dir, Page* owner);
	};
public:
	static uint32_t size;
private:
	const TableDataSlotRecord::Fields* data_fields_ = nullptr;//表数据页反序列化时用于解析记录

	PageHeader head_;//用于计算长度,剩余空间等。
	std::vector<SlotDir> slot_dirs_;//用于检索记录
	std::vector<std::unique_ptr<SlotRecord>> slot_records_;
	uint32_t last_offset_;//通用页偏移
public:
	Page();
	bool Serialize(char* target, SerializeDirection dir, Page* owner=nullptr);

	void PrintPageToConsole() const;
	bool LoadMetaPage(uint32_t page_id);
	bool AppendSuperRecord(std::string version, std::string super_name, std::string catalog_name, uint32_t catalog_page_id);
	bool AppendCatalogRecord(std::string database_name, uint32_t database_page_id);
	bool AppendDatabaseRecord(std::string table_name, uint32_t table_page_id);
	bool AppendTableMetaRecord(TableMetaFiledsSlotRecord& table_record);
	bool AppendTableMetaRecords(std::vector<TableMetaFiledsSlotRecord>& table_records);
	bool InsertTableMetaDataRecord(uint32_t meta_data_page_id);

	//表数据记录: record_id 在页内单调递增,删除后不复用; 修改会立即落盘
	bool InsertTableDataRecord(TableDataSlotRecord& tb_data_record);
	bool UpdateTableDataRecord(TableDataSlotRecord& tb_data_record);
	bool DeleteTableDataRecord(uint32_t record_id);
	const TableDataSlotRecord* SelectTableDataRecord(uint32_t record_id) const;
	void SetDataFields(const TableDataSlotRecord::Fields* f) { data_fields_ = f; }
	bool HasSpaceFor(uint32_t record_length) const;
	uint32_t Create(PageType type);
	const std::vector<std::unique_ptr<SlotRecord>>& GetSlotRecords()
	{
		return slot_records_;
	}
	void Config(uint32_t page_size) { size = page_size; }
	bool ResetPage();
};

//#end mini_db
}

#endif



