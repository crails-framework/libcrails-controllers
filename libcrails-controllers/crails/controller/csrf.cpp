#include "csrf.hpp"
#include <crails/context.hpp>
#include <crails/params.hpp>
#include <crails/utils/random_string.hpp>

using namespace std;
using namespace Crails;

const char* ExceptionCSRF::what() const throw()
{
  return "The CSRF token was missing or invalid and your identity couldn't be verified.";
}

CsrfController::CsrfController(Context& context) : BasicAuthenticationController(context)
{
}

void CsrfController::initialize()
{
  if (must_protect_from_forgery())
  {
    if (!session["csrf-token"].exists())
      reset_csrf_token();
    protect_from_forgery();
  }
}

void CsrfController::reset_csrf_token()
{
  session["csrf-token"] = generate_secure_token(16);
}

void CsrfController::protect_from_forgery()
{
  if (context->method() != Crails::HttpVerb::get && !(check_csrf_token()))
    throw ExceptionCSRF();
}

bool CsrfController::check_csrf_token()// const
{
  const string expected = session["csrf-token"].as<string>();
  auto         header   = request.find("X-CSRF-Token");

  if (header != request.end() && string(header->value()) == expected)
    return true;
  return params["csrf-token"].defaults_to<string>("") == expected;
}
