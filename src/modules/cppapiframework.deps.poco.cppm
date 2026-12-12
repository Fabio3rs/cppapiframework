module;

#include <Poco/Base64Encoder.h>
#include <Poco/Crypto/DigestEngine.h>
#include <Poco/DateTime.h>
#include <Poco/DateTimeFormat.h>
#include <Poco/DateTimeFormatter.h>
#include <Poco/DigestEngine.h>
#include <Poco/Dynamic/Var.h>
#include <Poco/Dynamic/VarHolder.h>
#include <Poco/Exception.h>
#include <Poco/HMACEngine.h>
#include <Poco/JSON/Array.h>
#include <Poco/JSON/Object.h>
#include <Poco/JSON/ParseHandler.h>
#include <Poco/JSON/Parser.h>
#include <Poco/Net/ConsoleCertificateHandler.h>
#include <Poco/Net/HTMLForm.h>
#include <Poco/Net/HTTPClientSession.h>
#include <Poco/Net/HTTPMessage.h>
#include <Poco/Net/HTTPRequest.h>
#include <Poco/Net/HTTPRequestHandler.h>
#include <Poco/Net/HTTPResponse.h>
#include <Poco/Net/HTTPSClientSession.h>
#include <Poco/Net/HTTPServerRequest.h>
#include <Poco/Net/HTTPServerResponse.h>
#include <Poco/Net/KeyConsoleHandler.h>
#include <Poco/Net/MailMessage.h>
#include <Poco/Net/Net.h>
#include <Poco/Net/NetSSL.h>
#include <Poco/Net/SSLManager.h>
#include <Poco/Nullable.h>
#include <Poco/NumberFormatter.h>
#include <Poco/ObjectPool.h>
#include <Poco/Redis/Client.h>
#include <Poco/Redis/Command.h>
#include <Poco/Redis/Type.h>
#include <Poco/SHA1Engine.h>
#include <Poco/SharedPtr.h>
#include <Poco/StreamCopier.h>
#include <Poco/Timespan.h>
#include <Poco/Types.h>
#include <Poco/URI.h>
#include <Poco/UTF8String.h>
#include <Poco/UUID.h>
#include <Poco/UUIDGenerator.h>

export module cppapiframework.deps.poco;

export namespace Poco {
using ::Poco::Base64Encoder;
using ::Poco::DateTime;
using ::Poco::DateTimeFormat;
using ::Poco::DateTimeFormatter;
using ::Poco::DigestEngine;
using ::Poco::Exception;
using ::Poco::HMACEngine;
using ::Poco::Int64;
using ::Poco::Nullable;
using ::Poco::NumberFormatter;
using ::Poco::ObjectPool;
using ::Poco::SHA1Engine;
using ::Poco::SharedPtr;
using ::Poco::StreamCopier;
using ::Poco::Timespan;
using ::Poco::URI;
using ::Poco::UTF8;
using ::Poco::UUID;
using ::Poco::UUIDGenerator;
}

export namespace Poco::Crypto {
using ::Poco::Crypto::CryptoException;
using ::Poco::Crypto::DigestEngine;
}

export namespace Poco::Dynamic {
using ::Poco::Dynamic::Var;
using ::Poco::Dynamic::VarHolder;
using ::Poco::Dynamic::VarHolderImpl;
}

export namespace Poco::JSON {
using ::Poco::JSON::Array;
using ::Poco::JSON::Handler;
using ::Poco::JSON::Object;
using ::Poco::JSON::ParseHandler;
using ::Poco::JSON::Parser;
}

export namespace Poco::Net {
using ::Poco::Net::ConsoleCertificateHandler;
using ::Poco::Net::Context;
using ::Poco::Net::HTMLForm;
using ::Poco::Net::HTTPClientSession;
using ::Poco::Net::HTTPMessage;
using ::Poco::Net::HTTPRequest;
using ::Poco::Net::HTTPRequestHandler;
using ::Poco::Net::HTTPResponse;
using ::Poco::Net::HTTPSClientSession;
using ::Poco::Net::HTTPServerRequest;
using ::Poco::Net::HTTPServerResponse;
using ::Poco::Net::KeyConsoleHandler;
using ::Poco::Net::MailMessage;
using ::Poco::Net::SSLManager;
using ::Poco::Net::initializeNetwork;
using ::Poco::Net::initializeSSL;
}

export namespace Poco::Redis {
using ::Poco::Redis::Array;
using ::Poco::Redis::BulkString;
using ::Poco::Redis::Client;
using ::Poco::Redis::Command;
using ::Poco::Redis::RedisType;
using ::Poco::Redis::RedisTypeTraits;
using ::Poco::Redis::Type;
}
