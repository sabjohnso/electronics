"""Print, as JSON, the environment that ESP-IDF's export.sh would set.

Usage: python3 esp_idf_environment.py <esp-idf-path>

Output: {"python": <ESP-IDF Python interpreter>, "environment": {VAR: value}}

This follows tools/activate.py from ESP-IDF v5.5: it asks idf_tools for the
Python virtual environment and for the tool paths.  It exits with status 1
and an explanation on stderr when the virtual environment is missing.
"""

import json
import os
import subprocess
import sys


def main(idf_path):
    tools_path = os.path.join(idf_path, 'tools')
    idf_tools = load_idf_tools(idf_path, tools_path)
    python_env_path, _, python, version = idf_tools.get_python_env_path()
    if not os.path.exists(python):
        sys.exit(f'The ESP-IDF Python environment {python_env_path} does not exist. '
                 f'Run {os.path.join(idf_path, "install.sh")} with this Python '
                 f'({sys.executable}) on PATH.')
    environment = compute_environment(
        idf_path=idf_path,
        tools_path=idf_tools.g.idf_tools_path,
        python_env_path=python_env_path,
        python=python,
        version=version,
        exported=exported_variables(tools_path, idf_path),
        current_path=os.environ['PATH'])
    print(json.dumps({'python': python, 'environment': environment}))


def compute_environment(idf_path, tools_path, python_env_path, python, version,
                        exported, current_path):
    """Combine the ESP-IDF settings with the variables `idf_tools.py export` printed."""
    environment = {
        'IDF_PATH': idf_path,
        'IDF_TOOLS_PATH': tools_path,
        'IDF_PYTHON_ENV_PATH': python_env_path,
        'ESP_IDF_VERSION': version,
    }
    environment.update(
        (key, value) for key, value in exported.items()
        if key not in ('PATH', 'IDF_DEACTIVATE_FILE_PATH'))
    tool_path = expand_path(exported.get('PATH', '$PATH'), current_path)
    environment['PATH'] = os.pathsep.join([os.path.dirname(python), tool_path])
    return environment


def expand_path(template, current_path):
    """Replace the $PATH placeholder in `idf_tools.py export` output with current_path."""
    return template.replace('$PATH', current_path)


def load_idf_tools(idf_path, tools_path):
    """Import ESP-IDF's idf_tools module and initialize it as activate.py does.

    This is the only place that uses idf_tools' internal interface.
    """
    sys.path.insert(0, tools_path)
    import idf_tools
    idf_tools.g.idf_path = idf_path
    idf_tools.g.idf_tools_path = (os.environ.get('IDF_TOOLS_PATH')
                                  or os.path.expanduser(idf_tools.IDF_TOOLS_PATH_DEFAULT))
    return idf_tools


def exported_variables(tools_path, idf_path):
    """Run `idf_tools.py export --format key-value` and return its variables."""
    result = subprocess.run(
        [sys.executable, os.path.join(tools_path, 'idf_tools.py'),
         'export', '--format', 'key-value'],
        env={**os.environ, 'IDF_PATH': idf_path},
        capture_output=True, text=True, check=True)
    return dict(line.split('=', 1) for line in result.stdout.splitlines() if '=' in line)


if __name__ == '__main__':
    main(os.path.realpath(sys.argv[1]))
