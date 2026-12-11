#pragma once
#include <string>
#include "../storage/Page.h"
#include "CatalogView.h"
#include <memory>
#include "../common/Singleton.h"
#include "RecordView.h"
/*
磁盘页/内存页之间的联系不那么紧密，如果要查找或者修改一个页和另一个页的关系，需要夸很多个页去查找或修改数据；
元数据对象，就是管理这些页的，对外提供一个操作接口，对内将页对象包装成super->catalog->database->table等，来为每个页对象分配
不同的身份，从而根据身份建立起管理页之间关系的目的，这些元数据对象，通过互相持有或者链式查找等方式来配合完成一些对外承诺的接口任务，
*/
namespace mini_db
{
	//引导页代理对象。
	struct SuperView: public Singleton<SuperView>
	{
		friend class Singleton<SuperView>;
		//页数据
		static constexpr uint32_t SuperPageID = 0;
	private:
		std::unique_ptr<Page> page_frame_;
		
		uint32_t page_id_;


		//辅助信息
		std::unique_ptr<CatalogView>catalog_;
	private:
		SuperView();

	public:
		bool Init(uint32_t page_size);
		bool Decode();
		bool Load();
		const std::unique_ptr<CatalogView>& Catalog() { return catalog_; }
		bool CreateCatalog(std::string version, std::string super_name, std::string catalog_name);
		bool DeleteRecord(std::string name);
	};

	extern SuperView& g_super_meta;
}