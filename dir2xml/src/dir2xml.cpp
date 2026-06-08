//============================================================================
// Name        : dir2xml.cpp
// Author      : ob
// Version     :
// Copyright   : Your copyright notice
// Description : Hello World in C++, Ansi-style
//============================================================================

#include <cctype>
#include <filesystem>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <tclap/CmdLine.h>

namespace fs = std::filesystem;

struct app_config
{
	std::string directory_name;
	std::string id_prefix = "id_prefix";
};

namespace fs_utils
{
	static inline void ltrim( std::string & s )
	{
		s.erase( s.begin(),
		         std::find_if( s.begin(), s.end(), []( unsigned char ch ) { return !std::isspace( ch ); } ) );
	}

	static inline void rtrim( std::string & s )
	{
		s.erase(
		    std::find_if( s.rbegin(), s.rend(), []( unsigned char ch ) { return !std::isspace( ch ); } ).base(),
		    s.end() );
	}

	static inline void trim( std::string & s )
	{
		ltrim( s );
		rtrim( s );
	}

	std::string convert_to_latin(const std::string &utf8i)
	{
		std::string utf8  = u8"абвгдеёжзийклмнопрстуфхцчшщъыьэюяАБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ ,";
		std::string utf8l = u8"abvgdeegzijklmnoprstufhccss_i_euaABVGDEEGZIJKLMNOPRSTUFXCCSS_I_EUA__";
		
	    std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t> utf8_utf16_conv;
	    std::u16string utf16  = utf8_utf16_conv.from_bytes(utf8);
		std::u16string utf16l = utf8_utf16_conv.from_bytes(utf8l);
		std::u16string utf16i = utf8_utf16_conv.from_bytes(utf8i);
		std::u16string utf16o;
		for (auto a :  utf16i)
		{
			bool found = false;
			for (unsigned i = 0; i < utf16.size(); i++)
			{
				if (utf16[i] == a)
				{
					found = true;
					utf16o += utf16l[i];
					break;
				}
			}
			if (!found) 
			{
				if (a >= 256)
					utf16o += '_';
				else
					utf16o += a;
			}
		}
		return utf8_utf16_conv.to_bytes(utf16o);
	}
	
	std::string format_title(const std::string & orig)
	{
		std::string result = std::filesystem::path(orig).stem().string();
		if (result.length() > 4 && (std::isdigit(result[0]) || (result[0] == 'I')))
		{
			result = result.substr(3);
		}
		unsigned pos = 0;
		while (pos < result.size() && (std::isdigit(result[pos]) || (result[pos] == '-') || (result[pos] == '_') || (result[pos] == ' ')))
		{
			pos++;
		}
		if (pos > 0)
		{
			result = result.erase(0, pos);
		}
		std::replace( result.begin(), result.end(), '_', ' ');
		trim(result);
		return result;
	}

	class file;
	class directory;
	class visitor {
		public:
		virtual void visit_file(file *f) = 0;
		virtual void visit_directory(directory *d) = 0;
		virtual ~visitor() {};
	};
	
	class node {
	public:
	enum class ttype {
		file,
		directory
	};
	std::string _basename;
	std::string _alias;
	ttype _t;
	node (const std::string & basename) :_basename(basename) {}
	virtual std::string to_string(const std::string& orig_parent_path, const std::string &id_prefix) const = 0;
	virtual ~node(){}
	virtual void accept(visitor* v) = 0;
};


class file : public node{
	public:
	file (const std::string & basename) :node(basename) { _t = ttype::file;}	
	std::string to_string(const std::string& orig_parent_path, const std::string &id_prefix) const override
	{
		static unsigned id = 0;
		std::string figure_id = id_prefix + std::to_string(id++);
		auto p = std::filesystem::path(_basename);
		std::string title = format_title(_basename);

		std::string orig_file_ref = orig_parent_path;
		if (orig_file_ref.size()) orig_file_ref += '/';
		orig_file_ref += _basename;

		std::string new_file_ref = convert_to_latin(orig_file_ref);

		std::filesystem::copy(orig_file_ref, new_file_ref);		

		std::string s = "<figure xml:id=\"pic_"+ figure_id + "\"><title>" + title + "</title><mediaobject><imageobject>"
		"<imagedata fileref=\"" + new_file_ref + "\" format=\"" + p.extension().string().substr(1)+ "\" width=\"750\"/></imageobject></mediaobject></figure>\n";
		return s;
	}
	void accept(visitor* v) override
	{
		v->visit_file(this);
	}
};

class directory : public file {
	public:
	std::vector<std::unique_ptr<node>> _nodes;
	directory(const std::string & basename) :file(basename){ _t = ttype::directory;}	
	std::string to_string(const std::string& orig_parent_path, const std::string &id_prefix) const override
	{
		static unsigned id = 0;
		std::string figure_id = id_prefix + std::to_string(id++);
		std::string title = format_title(_basename);
		
		std::string orig_file_ref = orig_parent_path;
		if (orig_file_ref.size()) orig_file_ref += '/';
		orig_file_ref += _basename;
		
		std::string new_file_ref = convert_to_latin(orig_file_ref);
		std::filesystem::create_directories(new_file_ref);

		std::string s = "<section><title>" + title + "</title><para></para>\n";
		for (auto & dir_entry : _nodes) {
			s += dir_entry->to_string(orig_file_ref, id_prefix);
		}
		s += "</section>\n";
		
		return s;
	}
	void accept(visitor* v) override
	{
		v->visit_directory(this);
	}
};

class tree_printer: public visitor
{
	int level = 0;
public:
	void visit_file(file* node) override
	{
		std::cout << node->_basename << '\n';
	}	
	void visit_directory(directory* node) override
	{
		level++;
		std::cout << node->_basename << ' ' << level << "(d)\n";
		for(auto & n:node-> _nodes)
		{
			n->accept(this);
		}
		level--;
	}
};

class file_stat_builder: public visitor
{
	std::map<unsigned, std::vector<std::string>> _stat;
	std::string _path;
public:
file_stat_builder(const std::string& root):_path(root){}
	void visit_file(file* node) override
	{
		std::string file_name = _path;
		if (!file_name.empty()) file_name += '/';
		file_name += node->_basename;
		unsigned file_size = std::filesystem::file_size(file_name);
		_stat[file_size].push_back(file_name);
	}	
	void visit_directory(directory* node) override
	{
		auto orig_path = _path;
		if (!_path.empty()) _path += '/';
		_path += node->_basename;
		for(auto & n:node-> _nodes)
		{
			n->accept(this);
		}
		_path = orig_path;
	}
	void print_stat()
	{
		for (const auto& sz: _stat)
		{
			if (sz.second.size() > 1)
			{
				std::cout << sz.first << '\n';
				for (const auto & f: sz.second)
				{
					std::cout << '\t' << f << '\n';
				}
			}
		}
	}
};


std::unique_ptr<directory> build_directory(const std::filesystem::path & target_path)
{
	std::unique_ptr<directory> result(new directory(target_path.filename()));
	try {
	    for (auto const& dir_entry : fs::directory_iterator{target_path}) {
	        if (fs::is_regular_file(dir_entry.path())) {
				result->_nodes.push_back(std::unique_ptr<file>(new file(dir_entry.path().filename().string())));
	        }
			else if (fs::is_directory(dir_entry.path())){
				result->_nodes.push_back(build_directory(dir_entry.path()));
			}
	    }
	} catch (fs::filesystem_error const& ex) {
	    std::cout << "Error occurred during file operations!" << ex.what() << std::endl;
	}
	return result;
}

void sort_directory(directory * root)
{
	std::sort(root->_nodes.begin(), root->_nodes.end(),
[](std::unique_ptr<node>& a, std::unique_ptr<node>& b)
      {
		if ((a->_t == node::ttype::directory) && (b->_t != node::ttype::directory))
		{
			return false;
		}
		else 		if ((a->_t != node::ttype::directory) && (b->_t == node::ttype::directory))
				{
					return true;
				}
				else {
					return a->_basename < b->_basename;
				}
       });
	 for (auto & dir_entry : root->_nodes) {
		switch (dir_entry->_t)
		{
			case node::ttype::file:
			{
				// nothing to do
				break;
			}
			case node::ttype::directory:
			{
				directory * d = static_cast<directory*>(dir_entry.get());
				sort_directory(d);
				break;
			}
		}
	  }
}
}

std::string process_directory(const app_config& c)
{
	const fs::path target_path{c.directory_name}; 
	auto root = fs_utils::build_directory(target_path);
	fs_utils::sort_directory(root.get());
//	fs_utils::tree_printer tp;
//	root->accept(&tp);
//	fs_utils::file_stat_builder fsb(c.directory_name);
//	root->_basename = "";
//	root->accept(&fsb);
//	fsb.print_stat();	
	return root->to_string("", c.id_prefix);
 	return "";
}


int main(int argc, const char * const argv[]) {
	app_config c;
	TCLAP::CmdLine cmd( "Gens", ' ', "0.0.1" );
	
	TCLAP::ValueArg<std::string> directory_name_arg(
	    "d", "directory-name",
	    "Directory to scan ", true,
	    "", "string" );
	cmd.add( directory_name_arg );

		TCLAP::ValueArg<std::string> id_prefix_arg(
	    "p", "id-prefix",
	    "Prefix to add before all IDs ", false,
	    "id_prefix", "string" );
	cmd.add( id_prefix_arg );

	cmd.parse( argc, argv );
	c.directory_name = directory_name_arg.getValue();
	c.id_prefix = id_prefix_arg.getValue();
	std::cout << process_directory(c) << std::endl;


    return 0;
}
