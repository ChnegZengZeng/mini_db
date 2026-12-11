#pragma once
#include <vector>
#include <memory>
#include "TableSchemaView.h"
#include <unordered_map>
#include "RecordView.h"

namespace mini_db
{
//database页代理
struct DatabaseView
{
private:
	//页存储信息-头-槽目录-槽记录
	std::unique_ptr<Page> page_frame_;

	uint32_t page_id_;
	//辅助信息
	std::unordered_map<uint32_t, std::unique_ptr<TableSchemaView>> tables_;
public:
	DatabaseView();

	uint32_t Create();
	bool Decode();
	bool Load(uint32_t page_id);
	bool CreateTable(std::string name);
	const std::unique_ptr<TableSchemaView>& Table(std::string table_name);
};


}