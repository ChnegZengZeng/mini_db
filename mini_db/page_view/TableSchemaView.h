#pragma once
#include "pch.h"
#include "Page.h"
#include "RecordView.h"
#include "Filed.h"

namespace mini_db {

struct TableDataView;

struct Index
{
	std::string name;
	std::vector<uint8_t> column_orders;
	bool is_unique = false;
	uint32_t root_page_id;
};
//table页代理
struct TableSchemaView
{
	using Filed = TableSchemaFiledRecord;
private:
	//页存储信息-头-槽目录-槽记录
	std::unique_ptr<Page> page_frame_;

	uint32_t page_id_;
	std::vector<std::unique_ptr<Filed>> fileds_;
	//辅助信息-关联对象
	std::unique_ptr<TableDataView> table_data_;
	std::vector<std::unique_ptr<Index>> indexs_;

public:
	TableSchemaView();
  ~TableSchemaView();
	uint32_t Create();
	const std::vector<std::unique_ptr<TableMetaFiledsSlotRecord>>& Fileds()const;
	const std::vector<std::unique_ptr<Index>>& Indexs();
	const std::unique_ptr<TableDataView>& GetTableData();
	bool CreateTableData();
	bool AppendFiled(const Filed& filed);
	bool AppendFileds(const std::vector<Filed>& fileds);
	bool AppendIndex(std::unique_ptr<Index> index);

	bool Decode();
	bool Load(uint32_t page_id);
};

}
