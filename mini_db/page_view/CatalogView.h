#pragma once
#include<vector>
#include <unordered_map>
#include "DatabaseView.h"
#include "Page.h"
#include "RecordView.h"

namespace mini_db
{
//系统目录页代理。
struct CatalogView
{
private:
	std::unique_ptr<Page> page_frame_;

	uint32_t page_id_;
	//辅助信息
	std::unordered_map<uint32_t, std::unique_ptr<DatabaseView>> databases_;

public:
	CatalogView();

	uint32_t Create();

	bool Decode();
	bool Load(uint32_t page_id);
	bool FlushPage();
			
	bool CreateDatabase(std::string name);
	const std::unique_ptr<DatabaseView>& Database(std::string database_name);
};

}

