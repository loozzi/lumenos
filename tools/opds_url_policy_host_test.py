#!/usr/bin/env python3
"""OPDS redirect/credential policy host test (1.6.5)."""
import pathlib, subprocess, tempfile
ROOT = pathlib.Path(__file__).resolve().parents[1]
SRC = r'''
#include <assert.h>
#include <stdio.h>
#include "opds_url_policy.h"
#define C "https://lib.example.com:443/opds"
int main(void){
 assert(opds_same_origin("https://A.example.com/x","https://a.EXAMPLE.com:443/y"));
 assert(!opds_same_origin("https://a.com/x","http://a.com/x"));
 assert(!opds_same_origin("https://a.com:8443/","https://a.com/"));
 assert(!opds_same_origin("https://a.com.evil.net/","https://a.com/"));
 assert(opds_same_origin("http://u:p@a.com:8080/q","http://a.com:8080/z"));
 assert(!opds_same_origin("ftp://a.com/","ftp://a.com/"));
 assert(opds_auth_allowed(C,"https://lib.example.com/opds/next"));
 assert(!opds_auth_allowed(C,"https://cdn.example.net/b.epub"));
 assert(opds_auth_allowed("http://nas.local/opds","https://nas.local/opds"));
 assert(!opds_auth_allowed("https://nas.local/opds","http://nas.local/opds"));
 assert(opds_redirect_policy(C,C,"https://lib.example.com/a")==OPDS_REDIRECT_FOLLOW);
 assert(opds_redirect_policy(C,C,"https://cdn.example.net/a")==OPDS_REDIRECT_FOLLOW_NO_AUTH);
 assert(opds_redirect_policy(C,C,"http://lib.example.com/a")==OPDS_REDIRECT_REJECT);
 assert(opds_redirect_policy(C,C,"file:///etc/passwd")==OPDS_REDIRECT_REJECT);
 assert(opds_redirect_policy(C,"http://lib.example.com/","https://lib.example.com/x")==OPDS_REDIRECT_FOLLOW);
 assert(opds_redirect_policy(C,"https://cdn.x/","https://lib.example.com/x")==OPDS_REDIRECT_FOLLOW);
 assert(opds_redirect_policy(C,C,"https://:99999/")==OPDS_REDIRECT_REJECT);
 puts("PASS OPDS policy: same-origin, HTTPS upgrade, downgrade/non-http refused, cross-host drops credentials");
 return 0;}
'''
with tempfile.TemporaryDirectory() as d:
    d = pathlib.Path(d); (d/'t.c').write_text(SRC)
    subprocess.run(['cc','-std=gnu11','-Wall','-Wextra','-Werror','-fsanitize=address,undefined',
                    '-I'+str(ROOT/'firmware/shared/main/book'), str(d/'t.c'), '-o', str(d/'t')], check=True)
    subprocess.run([str(d/'t')], check=True)
