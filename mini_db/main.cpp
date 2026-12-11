#include "common/pch.h"
#include "page_view/Config_1.h"
#include "page_view/MetaService.h"


using namespace  mini_db;
int main()
{
	do
	{
		mini_db::page_view::Config config;
		config.table_name = "product";

		if(!MetaService::InitMetaSystem()) break;
		if (!MetaService::CreateCatalog("1.0.0", super_meta, catalog_name)) break;
		if(!MetaService::CreateDatabase(database_name)) break;
		if (!MetaService::CreateTable(table_name, database_name)) break;
		std::vector<Filed> fileds{
			{ 0,"id",		   DataType::Int64,  0, 0, false, 10, "商品编号" },
			{ 0,"name",		   DataType::Char64, 0, 1, false, 64, "商品名称" },
			{ 0,"price",	   DataType::Double, 0, 2, false, 2, "商品价格" },
			{ 0,"deadline",    DataType::Int64,  0, 3, false, 32, "生产截止日期"},
			{ 0,"source_area", DataType::Char64, 0, 4, false, 128, "产地" }
		};
		if (!MetaService::AppendFileds(fileds, table_name, database_name)) break;

		TableDataRecord record(MetaService::GetTableMete(table_name, database_name));
		record.Set(0, (uint32_t)0); record.Set(1, "金华火腿"); record.Set(2, 5.00); 
		record.Set(3, (uint32_t)21545484); record.Set(4, "浙江金华");
		if (!MetaService::InsertRecord(record, table_name, database_name))break;
		break;
	} while (true);

	while (true)
	{
		std::this_thread::sleep_for(std::chrono::seconds(10));
	}
	return -1;
 }