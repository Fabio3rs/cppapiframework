module;

#include <pistache/endpoint.h>
#include <pistache/http.h>
#include <pistache/router.h>

export module cppapiframework.deps.pistache;

// Re-export the header declarations with their original library linkage.
export namespace Pistache {
using ::Pistache::Address;
using ::Pistache::DynamicStreamBuf;
using ::Pistache::Ipv4;
using ::Pistache::Port;
using ::Pistache::StreamCursor;

namespace Http {
using ::Pistache::Http::Code;
using ::Pistache::Http::Cookie;
using ::Pistache::Http::Endpoint;
using ::Pistache::Http::Handler;
using ::Pistache::Http::HttpError;
using ::Pistache::Http::Method;
using ::Pistache::Http::Request;
using ::Pistache::Http::RequestParser;
using ::Pistache::Http::Response;
using ::Pistache::Http::ResponseWriter;
using ::Pistache::Http::ends;
using ::Pistache::Http::serveFile;

namespace Header {
using ::Pistache::Http::Header::Accept;
using ::Pistache::Http::Header::Authorization;
using ::Pistache::Http::Header::Collection;
using ::Pistache::Http::Header::ContentLength;
using ::Pistache::Http::Header::Header;
}

namespace Mime {
using ::Pistache::Http::Mime::MediaType;
using ::Pistache::Http::Mime::Subtype;
using ::Pistache::Http::Mime::Suffix;
using ::Pistache::Http::Mime::Type;
}

namespace Private {
using ::Pistache::Http::Private::ParserImpl;
using ::Pistache::Http::Private::State;
using ::Pistache::Http::Private::Step;
using ::Pistache::Http::Private::StepId;
}
}

namespace Meta::Hash {
using ::Pistache::Meta::Hash::fnv1a;
}

namespace Rest {
using ::Pistache::Rest::Request;
using ::Pistache::Rest::Route;
using ::Pistache::Rest::Router;

namespace Private {
using ::Pistache::Rest::Private::RouterHandler;
}

namespace Routes {
using ::Pistache::Rest::Routes::Delete;
using ::Pistache::Rest::Routes::Get;
using ::Pistache::Rest::Routes::Head;
using ::Pistache::Rest::Routes::Options;
using ::Pistache::Rest::Routes::Patch;
using ::Pistache::Rest::Routes::Post;
using ::Pistache::Rest::Routes::Put;
using ::Pistache::Rest::Routes::bind;
}
}

namespace Tcp {
using ::Pistache::Tcp::Handler;
using ::Pistache::Tcp::Options;
using ::Pistache::Tcp::Peer;
}
}
