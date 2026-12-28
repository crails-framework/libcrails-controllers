#include <crails/environment.hpp>
#include <crails/controller/csrf.hpp>
#include "../test_support.hpp"

#undef NDEBUG
#include <cassert>

using namespace Crails;
using namespace Support;
using namespace std;

struct Protected : public Crails::CsrfController
{
  Protected(Crails::Context& context) : Crails::CsrfController(context) {}
  using Crails::CsrfController::reset_csrf_token;
};

struct Exempt : public Crails::CsrfController
{
  Exempt(Crails::Context& context) : Crails::CsrfController(context) {}
  bool must_protect_from_forgery() const override { return false; }
};

// One request, on the session shared by all the fixtures
static bool accepted(HttpVerb verb, const string& field = "", const string& header = "")
{
  map<string,string> headers;

  if (!header.empty())
    headers["X-CSRF-Token"] = header;

  Fixture fixture(verb, headers);
  if (!field.empty())
    fixture.params()["csrf-token"] = field;
  Protected controller(*fixture);

  try { controller.initialize(); }
  catch (const ExceptionCSRF&) { return false; }
  return true;
}

static string token() { return MemorySessionStore::cookie["csrf-token"].defaults_to<string>(""); }

int main()
{
  Crails::environment = Crails::Test;
  Setup setup;

  // A new session never accepts a request without its token
  assert(!accepted(HttpVerb::post));
  MemorySessionStore::reset();
  assert(!accepted(HttpVerb::delete_));
  MemorySessionStore::reset();

  assert(accepted(HttpVerb::get));
  const string first = token();
  assert(first.size() == 32 && first.find_first_not_of("0123456789abcdef") == string::npos);

  // Two tabs, a resubmission after going back, parallel scripts: the same token keeps working
  assert(accepted(HttpVerb::post, first));
  assert(accepted(HttpVerb::get));
  assert(accepted(HttpVerb::post, first));
  assert(accepted(HttpVerb::patch, "", first));
  assert(accepted(HttpVerb::delete_, "", first));
  assert(token() == first);

  // Field or header: one right value is enough, no right value is rejected
  assert(accepted(HttpVerb::post, first, "outdated"));
  assert(accepted(HttpVerb::post, "outdated", first));
  assert(!accepted(HttpVerb::post, "outdated", "outdated"));
  assert(!accepted(HttpVerb::post));
  assert(token() == first);

  // Sign in and sign out replace the token, which is at once available to the response
  {
    Fixture fixture;
    Protected controller(*fixture);

    controller.reset_csrf_token();
    assert(token().size() == 32 && token() != first);
  }
  assert(!accepted(HttpVerb::post, first));
  assert(accepted(HttpVerb::post, token()));

  // A protected controller creates the token when the session has none
  MemorySessionStore::reset();
  assert(accepted(HttpVerb::get));
  assert(token().size() == 32);

  // An unprotected one does not: nothing goes in the session
  MemorySessionStore::reset();
  {
    Fixture fixture(HttpVerb::post);
    Exempt controller(*fixture);

    controller.initialize();
    assert(MemorySessionStore::cookie.as_data().count() == 0);
  }

  return 0;
}
