"""Call DuckStation's native Streamable HTTP MCP server using the stdlib.

Examples:
  python tools/duckstation_http.py list
  python tools/duckstation_http.py call get_status
  python tools/duckstation_http.py call read_memory --args-file arguments.json

Uses an initialize-based session, discovers tool schemas, and closes the session.
Port 2346 is HTTP MCP, not GDB RSP. No connect/resume is sent to the emulated CPU.
"""
import argparse
import json
from pathlib import Path
import sys
import urllib.error
import urllib.request


class NativeMCP:
    def __init__(self, url='http://127.0.0.1:2346/mcp', timeout=15, *,
                 client_name='duckstation-http', owner=None, task=''):
        self.url = url
        self.timeout = timeout
        self.session = None
        self.sequence = 0
        self.version = '2025-11-25'
        self.client_name = client_name
        self.owner = owner
        self.task = task
        # Local emulator traffic must not go through a configured HTTP proxy.
        self.http = urllib.request.build_opener(urllib.request.ProxyHandler({}))

    def request(self, method, params=None, notification=False):
        payload = {'jsonrpc': '2.0', 'method': method}
        if not notification:
            self.sequence += 1
            payload['id'] = self.sequence
        if params is not None:
            payload['params'] = params
        headers = {'Content-Type': 'application/json',
                   'Accept': 'application/json, text/event-stream'}
        if self.session:
            headers['MCP-Session-Id'] = self.session
            headers['MCP-Protocol-Version'] = self.version
        req = urllib.request.Request(self.url, json.dumps(payload).encode(), headers)
        try:
            with self.http.open(req, timeout=self.timeout) as response:
                if response.headers.get('MCP-Session-Id'):
                    self.session = response.headers['MCP-Session-Id']
                if response.status in (202, 204):
                    return None
                if 'text/event-stream' in response.headers.get('Content-Type', ''):
                    # Consume events until the response to this exact request.
                    event_data = []
                    while True:
                        line = response.readline()
                        if not line:
                            raise RuntimeError('MCP SSE ended before the matching response')
                        line = line.decode('utf-8').rstrip('\r\n')
                        if line.startswith('data:'):
                            event_data.append(line[5:].lstrip(' '))
                        elif not line and event_data:
                            message = json.loads('\n'.join(event_data))
                            event_data = []
                            if message.get('id') == payload.get('id'):
                                break
                else:
                    message = json.load(response)
        except urllib.error.HTTPError as error:
            detail = error.read().decode('utf-8', errors='replace')
            raise RuntimeError(f'MCP HTTP {error.code}: {detail}') from error
        if message.get('id') != payload.get('id'):
            raise RuntimeError('MCP response id does not match request')
        if 'error' in message:
            raise RuntimeError(f'MCP JSON-RPC error: {message["error"]}')
        return message['result']

    def __enter__(self):
        try:
            result = self.request('initialize', {
                'protocolVersion': self.version, 'capabilities': {},
                'clientInfo': {'name': self.client_name, 'version': '1.0'}})
            self.version = result['protocolVersion']
            self.server_info = result['serverInfo']
            self.request('notifications/initialized', notification=True)
            if self.owner is not None:
                identity = self.call('mcp_identity', {
                    'action': 'set', 'owner': self.owner, 'task': self.task})
                if identity.get('isError'):
                    raise RuntimeError(f'MCP identity assignment failed: {identity}')
            return self
        except Exception:
            self.close()
            raise

    def close(self):
        if self.session:
            req = urllib.request.Request(self.url, method='DELETE', headers={
                'MCP-Session-Id': self.session, 'MCP-Protocol-Version': self.version})
            try:
                with self.http.open(req, timeout=self.timeout):
                    pass
            except (OSError, urllib.error.URLError) as error:
                print(f'MCP session cleanup failed: {error}', file=sys.stderr)
            finally:
                self.session = None

    def __exit__(self, *_):
        self.close()

    def list_tools(self):
        result = []
        cursor = None
        while True:
            page = self.request('tools/list', {'cursor': cursor} if cursor else {})
            result.extend(page['tools'])
            cursor = page.get('nextCursor')
            if not cursor:
                return result

    def call(self, name, arguments=None):
        return self.request('tools/call', {'name': name, 'arguments': arguments or {}})


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--url', default='http://127.0.0.1:2346/mcp')
    parser.add_argument('--out', type=Path)
    parser.add_argument('--client-name', default='duckstation-http')
    parser.add_argument('--owner', help='Explicit LLM assignment on your owned endpoint; requires the identity fork build')
    parser.add_argument('--task', default='')
    sub = parser.add_subparsers(dest='action', required=True)
    sub.add_parser('list')
    call = sub.add_parser('call')
    call.add_argument('tool')
    call.add_argument('--args-file', type=Path)
    args = parser.parse_args()
    with NativeMCP(args.url, client_name=args.client_name, owner=args.owner, task=args.task) as client:
        if args.action == 'list':
            result = {'server': client.server_info, 'tools': client.list_tools()}
        else:
            arguments = json.loads(args.args_file.read_text(encoding='utf-8')) if args.args_file else {}
            result = client.call(args.tool, arguments)
    rendered = json.dumps(result, indent=2)
    if args.out:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(rendered + '\n', encoding='utf-8')
        print(f'Wrote {args.out}')
    else:
        print(rendered)
    if result.get('isError'):
        raise SystemExit(1)


if __name__ == '__main__':
    main()
