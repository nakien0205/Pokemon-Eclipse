"""Serial local Unreal MCP requests for the StartTown authoring session."""
import argparse
import base64
import json
from pathlib import Path
import urllib.request

SESSION = None


def request(method, params):
    global SESSION
    if SESSION is None and method != 'initialize':
        request('initialize', {'protocolVersion': '2025-11-25', 'capabilities': {},
            'clientInfo': {'name': 'StartTownAuthoring', 'version': '1'}})
    payload = json.dumps({'jsonrpc': '2.0', 'id': 1, 'method': method, 'params': params}).encode()
    headers = {'Content-Type': 'application/json', 'Accept': 'application/json, text/event-stream'}
    if SESSION:
        headers['Mcp-Session-Id'] = SESSION
    req = urllib.request.Request('http://127.0.0.1:8000/mcp', data=payload,
        headers=headers)
    with urllib.request.urlopen(req, timeout=180) as response:
        SESSION = response.headers.get('Mcp-Session-Id', SESSION)
        raw = response.read().decode()
    if raw.lstrip().startswith('data:') or raw.lstrip().startswith('event:'):
        raw = next(line[5:].strip() for line in raw.splitlines() if line.startswith('data:'))
    result = json.loads(raw)
    if 'error' in result:
        raise RuntimeError(result['error'])
    return result['result']


def tool(name, arguments):
    return request('tools/call', {'name': name, 'arguments': arguments})


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('name')
    parser.add_argument('--args', default='{}')
    parser.add_argument('--args-file')
    parser.add_argument('--output')
    parser.add_argument('--script')
    parser.add_argument('--library', action='append', default=[])
    parser.add_argument('--data')
    parser.add_argument('--image')
    args = parser.parse_args()
    arguments = json.loads(Path(args.args_file).read_text(encoding='utf-8')) if args.args_file else json.loads(args.args)
    if args.script:
        source = '\n'.join(Path(p).read_text(encoding='utf-8') for p in args.library+[args.script])
        if args.data:
            source = 'import json\nDATA=json.loads('+repr(Path(args.data).read_text(encoding='utf-8'))+')\n'+source
        arguments = {'toolset_name': 'editor_toolset.toolsets.programmatic.ProgrammaticToolset',
            'tool_name': 'execute_tool_script', 'arguments': {'script': source}}
    result = request('tools/list', {}) if args.name == 'tools/list' else tool(args.name, arguments)
    if args.image:
        data = json.loads(next(c['text'] for c in result['content'] if c['type'] == 'text'))['returnValue']
        Path(args.image).write_bytes(base64.b64decode(data.pop('image')['data']))
        print(json.dumps(data))
        return
    rendered = json.dumps(result, ensure_ascii=False, indent=2)
    if args.output:
        Path(args.output).write_text(rendered, encoding='utf-8')
        print(args.output)
    else:
        print(rendered)


if __name__ == '__main__':
    main()
