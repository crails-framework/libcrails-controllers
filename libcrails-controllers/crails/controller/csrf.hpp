#ifndef  CRAILS_CSRF_CONTROLLER_HPP
# define CRAILS_CSRF_CONTROLLER_HPP

# include "action.hpp"
# include "basic_authentication.hpp"
# include <crails/http_error.hpp>

namespace Crails
{
  struct ExceptionCSRF : public HttpException<HttpStatus::forbidden>
  {
    const char* what(void) const throw() override;
  };

  class CsrfController : public BasicAuthenticationController
  {
  public:
    void         initialize() override;
  protected:
    CsrfController(Context&);

    // WARNING: when false, generation of CSRF token is ALSO disabled, a csrf token check will fail if the client makes a protected non-GET request and never went to a protected controller before.
    virtual bool must_protect_from_forgery() const { return true; }
    void reset_csrf_token();

  private:
    void         protect_from_forgery(void);
    bool         check_csrf_token(void);// const;
  };
}

#endif
