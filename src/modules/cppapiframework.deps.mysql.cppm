module;

#include <cppconn/connection.h>
#include <cppconn/driver.h>
#include <cppconn/exception.h>
#include <cppconn/parameter_metadata.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <cppconn/resultset_metadata.h>
#include <cppconn/sqlstring.h>
#include <cppconn/statement.h>
#include <mysql_connection.h>
#include <mysql_driver.h>

export module cppapiframework.deps.mysql;

export namespace sql {
using ::sql::Connection;
using ::sql::Driver;
using ::sql::ParameterMetaData;
using ::sql::PreparedStatement;
using ::sql::ResultSet;
using ::sql::ResultSetMetaData;
using ::sql::SQLException;
using ::sql::SQLString;
using ::sql::Statement;

namespace mysql {
using ::sql::mysql::MySQL_Connection;
using ::sql::mysql::MySQL_Driver;
using ::sql::mysql::get_driver_instance;
}
}

export using ::get_driver_instance;
