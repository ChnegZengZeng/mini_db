#pragma once

#include "Filed.h"
#include "TableDataView.h"
#include "RecordView.h"
namespace mini_db
{

	struct MetaService
	{
		static bool InitMetaSystem();
		static bool CreateCatalog(std::string version, std::string super_name, std::string catalog_name);
		static bool CreateDatabase(std::string database_name);
		static bool CreateTable(std::string table_name, std::string database_name);
		static const TableSchemaView* GetTableSchemaView(std::string table_name, std::string database_name);
		static bool AppendFiled(const Filed& filed, std::string table_name, std::string database_name);
		static bool AppendFileds(const std::vector<Filed>& fileds, std::string table_name, std::string database_name);
		static bool InsertRecord(TableDataRecord record, std::string table_name, std::string database_name);
		static bool DeleteRecord(uint32_t record_id, TableDataRecord& record, std::string table_name, std::string database_name);
		static bool UpdateRecord(TableDataRecord record, std::string table_name, std::string database_name);
		static bool SelectRecord(uint32_t record_id, TableDataRecord &record, std::string table_name, std::string database_name);
	};
}
