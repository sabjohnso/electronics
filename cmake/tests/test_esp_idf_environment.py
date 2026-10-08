"""Tests for the pure functions in cmake/esp_idf_environment.py."""

import os

from hypothesis import given, strategies as st

from esp_idf_environment import compute_environment, expand_path

path_entries = st.lists(
    st.text(st.characters(blacklist_characters=os.pathsep + '$\n'), min_size=1),
    max_size=5)


@given(exported=path_entries, current=path_entries)
def test_expand_path_replaces_placeholder_with_current_path(exported, current):
    template = os.pathsep.join(exported + ['$PATH'])
    current_path = os.pathsep.join(current)

    assert expand_path(template, current_path) == os.pathsep.join(exported + [current_path])


@given(path=st.text(st.characters(blacklist_characters='$')))
def test_expand_path_leaves_a_path_without_placeholder_unchanged(path):
    assert expand_path(path, '/usr/bin') == path


def test_environment_puts_the_esp_idf_python_first_on_path():
    environment = compute_environment(
        idf_path='/idf',
        tools_path='/tools',
        python_env_path='/env',
        python='/env/bin/python',
        version='5.5',
        exported={'PATH': '/xtensa/bin:$PATH', 'IDF_DEACTIVATE_FILE_PATH': '/tmp/x'},
        current_path='/usr/bin')

    assert environment == {
        'IDF_PATH': '/idf',
        'IDF_TOOLS_PATH': '/tools',
        'IDF_PYTHON_ENV_PATH': '/env',
        'ESP_IDF_VERSION': '5.5',
        'PATH': '/env/bin:/xtensa/bin:/usr/bin',
    }
