#define SC_TEST_NO_LEGACY_SNAPSHOT 1
#include "Studio.cpp"
#include <cassert>
#include <string>
int main(){
#if SC_WIFI_ENABLED
    lockCPU=xSemaphoreCreateMutex();
    webBegin();
    assert(web.request("/",HTTP_GET)==200);
    assert(web.body==webHTML);
    assert(web.responseHeaders.count("Content-Encoding")==0);
    assert(web.responseHeaders["Vary"]=="Accept-Encoding");
    web.requestHeaders["Accept-Encoding"]="gzip, deflate, br";
    assert(web.request("/",HTTP_GET)==200);
    assert(web.responseHeaders["Content-Encoding"]=="gzip");
    assert(web.body.size()==sizeof(webHTMLGzip));
    assert(!memcmp(web.body.data(),webHTMLGzip,web.body.size()));
    web.requestHeaders["Accept-Encoding"]="br, gzip;q=0";
    assert(web.request("/",HTTP_GET)==200 && web.body==webHTML);
    assert(web.responseHeaders.count("Content-Encoding")==0);
    assert(webAcceptsGzip("br, gzip; q=0.5"));
    assert(!webAcceptsGzip("xgzip"));
    assert(!webAcceptsGzip("gzip;q=0.0"));
    assert(!webAcceptsGzip("br"));
#endif
    puts("PASS negotiated gzip, plain fallback, q=0 and Vary header");
}
