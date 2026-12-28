#include <cassert>
#include <cstdio>
#include <cstring>
#include "json_out.h"

int main() {
  char b[900];
  const float tcp[6] = {1.0f, -2.5f, 581.5f, -90.0f, 0.0f, 45.0f};

  const AxisSnap a[2] = {{1, true, true, 1, 9.99f, 5.5f, true}, {2, false, false, 0, 0.0f, 0.0f, false}};
  size_t n = buildStatusJson(b, sizeof b, a, 2, true, true, 1, 0, 0.0f, 0.0f, 2, 5, tcp);
  assert(n > 0 && n == strlen(b));
  assert(!strcmp(b,
                 "{\"t\":\"st\",\"mode\":1,\"armed\":1,\"cl\":1,\"seq\":{\"i\":2,\"n\":5},"
                 "\"learn\":{\"id\":0,\"min\":0.00,\"max\":0.00},"
                 "\"tcp\":[1.0,-2.5,581.5,-90.0,0.0,45.0],\"axes\":["
                 "{\"id\":1,\"on\":1,\"en\":1,\"s\":1,\"d\":9.99,\"v\":5.50,\"rf\":1},"
                 "{\"id\":2,\"on\":0,\"en\":0,\"s\":0,\"d\":0.00,\"v\":0.00,\"rf\":0}]}"));

  const GripSnap gs{true, false, 40, 0, 312, 3};
  n = buildStatusJson(b, sizeof b, a, 2, true, true, 1, 0, 0.0f, 0.0f, 2, 5, tcp, &gs);
  assert(n > 0 && strstr(b, "\"gr\":{\"on\":1,\"sim\":0,\"p\":40,\"t\":0,\"ma\":312,\"f\":3},\"axes\":["));

  char small[20];
  assert(buildStatusJson(small, sizeof small, a, 2, true, true, 1, 0, 0.0f, 0.0f, 0, 0, tcp) == 0);  // nem fér be

  const AxisConfig c[1] = {{1, 26.0f, true, -90.0f, 90.0f, 130, 50}};
  assert(buildConfigJson(b, sizeof b, c, 1) > 0);
  assert(!strcmp(b, "{\"t\":\"cfg\",\"axes\":[{\"id\":1,\"gear\":26.000,\"inv\":1,\"min\":-90.0,\"max\":90.0,\"rpm\":130,\"acc\":50}]}"));

  assert(buildLogJson(b, sizeof b, "J1 \"hiba\"\n\\") > 0);
  assert(!strcmp(b, "{\"t\":\"log\",\"m\":\"J1 \\\"hiba\\\"\\n\\\\\"}"));

  assert(buildNetJson(b, sizeof b, "AP", "192.168.4.1", "Armold-Robot") > 0);
  assert(!strcmp(b, "{\"t\":\"net\",\"mode\":\"AP\",\"ip\":\"192.168.4.1\",\"ssid\":\"Armold-Robot\"}"));

  assert(buildLearnedJson(b, sizeof b, 3, -12.5f, 88.25f) > 0);
  assert(!strcmp(b, "{\"t\":\"learned\",\"id\":3,\"min\":-12.50,\"max\":88.25}"));

  std::puts("OK");
}
