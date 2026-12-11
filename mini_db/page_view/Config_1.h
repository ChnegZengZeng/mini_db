#include <string>
namespace mini_db
{
	namespace page_view
	{
		struct Config
		{
			std::string db_file = "untitled.db";
			uint32_t page_size = 4096;

			std::string default_catalog_name{ "mini_catalog" };
			std::string default_database_name{ "mini_db" };
			std::string table_name;
		};
	}
}