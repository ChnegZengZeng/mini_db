#include "pch.h"

#include "MetaService.h"
#include "SuperView.h"

namespace mini_db
{


bool MetaService::InitMetaSystem()
{
	g_super_meta.Init(4096);
	return false;
}


bool MetaService::CreateCatalog(std::string version, std::string super_name, std::string catalog_name)
{
	return 	g_super_meta.CreateCatalog(version, super_name, catalog_name);
}

bool MetaService::CreateDatabase(std::string database_name)
{
	return 	g_super_meta.Catalog()->CreateDatabase(database_name);
}

bool MetaService::CreateTable(std::string table_name, std::string database_name)
{
	return 	g_super_meta.Catalog()->Database(database_name)->CreateTable(table_name);
}

const TableSchemaView* MetaService::GetTableSchemaView(std::string table_name, std::string database_name)
{
	// TODO: 在此处插入 return 语句
	return g_super_meta.Catalog()->Database(database_name)->Table(table_name).get();
}


bool MetaService::AppendFiled(const Filed& filed, std::string table_name, std::string database_name)
{
	auto& table = g_super_meta.Catalog()->Database(database_name)->Table(table_name);
	return 	table->AppendFiled(filed);
}

bool MetaService::AppendFileds(const std::vector<Filed>& fileds, std::string table_name, std::string database_name)
{
	do
	{
		auto& table = g_super_meta.Catalog()->Database(database_name)->Table(table_name);
		if (!table->AppendFileds(fileds)) break;
		return true;
	} while (true);

	return false;
}

bool MetaService::InsertRecord(TableDataRecord record, std::string table_name, std::string database_name)
{
	do
	{
		auto& table = g_super_meta.Catalog()->Database(database_name)->Table(table_name);
		if (!table->GetTableData())
		{
			table->CreateTableData();
		}
		const auto& table_data = table->GetTableData();
		if (!table_data->Insert(record)) break;
		return true;
	} while (true);

	return false;
}

bool MetaService::DeleteRecord(uint32_t record_id, TableDataRecord& record, std::string table_name, std::string database_name)
{
	do
	{
		auto& table = g_super_meta.Catalog()->Database(database_name)->Table(table_name);
		if (!table->GetTableData())
		{
			table->CreateTableData();
		}
		const auto& table_data = table->GetTableData();
		if (!table_data->Delete(record_id)) break;
		return true;
	} while (true);

	return false;
}

bool MetaService::UpdateRecord(TableDataRecord record, std::string table_name, std::string database_name)
{
	do
	{
		auto& table = g_super_meta.Catalog()->Database(database_name)->Table(table_name);
		if (!table->GetTableData())
		{
			table->CreateTableData();
		}
		const auto& table_data = table->GetTableData();
		if (!table_data->Update(record)) break;
		return true;
	} while (true);

	return false;
}

bool MetaService::SelectRecord(uint32_t record_id, TableDataRecord& record, std::string table_name, std::string database_name)
{
	do
	{
		auto& table = g_super_meta.Catalog()->Database(database_name)->Table(table_name);
		if (!table->GetTableData())
		{
			table->CreateTableData();
		}
		const auto& table_data = table->GetTableData();
		auto data_record = table_data->Select(record_id);
		if (data_record->record_id_ == InvalidSlotId) break;
		return true;
	} while (true);

	return false;
}

}
