#ifndef SIOMS_WEB_SERVER_H
#define SIOMS_WEB_SERVER_H

#include <memory>
#include <string>

#include "sioms/web/ApiController.h"

namespace sioms {
namespace web {

/**
 * @brief Embedded HTTP REST + static file server using cpp-httplib.
 */
class WebServer {
public:
    /** @brief Constructs WebServer serving staticRoot and wiring routes to controller. */
    WebServer(std::shared_ptr<ApiController> controller, std::string staticRoot);

    /** @brief Destructor stops server if still running. */
    ~WebServer();

    /** @brief Starts blocking HTTP listener on host:port (returns false on bind error). */
    bool listen(const std::string& host, int port);

    /** @brief Binds to port (0 = ephemeral) and returns the bound port, then runs in background via listenAfterBind(). */
    int bindToPort(const std::string& host, int port = 0);

    /** @brief Serves bound socket until stop() is called. */
    bool listenAfterBind();

    /** @brief Signals server to stop accepting and exit listen(). */
    void stop();

private:
    struct Impl;
    std::shared_ptr<ApiController> controller_;
    std::string staticRoot_;
    std::unique_ptr<Impl> impl_;

    void registerRoutes();
};

}  // namespace web
}  // namespace sioms

#endif  // SIOMS_WEB_SERVER_H
