#! /usr/bin/env bash
set -e -u
# !! EDITS TO THIS FILE ARE LOST DURING UPDATES BY xrst.git/tools/dev_tools.sh !!
# SPDX-License-Identifier: EPL-2.0 OR GPL-2.0-or-later
# SPDX-FileCopyrightText: Bradley M. Bell <bradbell@seanet.com>
# SPDX-FileContributor: 2026 Bradley M. Bell
# ----------------------------------------------------------------------------
# script_path
script_dir="$( dirname -- "${BASH_SOURCE[0]}" )"
script_dir="$( cd -- "$script_dir" &> /dev/null && pwd )"
script_path="$script_dir/$(basename $0)"
#
# tools/run_xrst.sh flags
# possible flags
# --help                     print the run_xrst.sh help message
# --target_tex               create tex (instead of html) files
# --exclude_dev              exclude developer documentation
# --suppress_spell_warnings  do not check for documentation spelling errors
# --rst_line_numbers         sphinx errors and warnings use rst line numbers
# --replace_spell_commands   replace xrst_spell commands assuming no errors
# --external_links           check documentation external links
#
# xrst.toml
# The group_list argument will be automatically extracted from xrst.toml
#
# .readthedocs
# The index_page_name will be automatically extracted from .readthedocs.yaml
# ----------------------------------------------------------------------------
# bash function that echos and executes a command
echo_eval() {
    echo $*
    eval $*
}
#
# grep, sed
source tools/grep_and_sed.sh
#
# index_page_name
source tools/dev_settings.sh
# -----------------------------------------------------------------------------
if [ ! -e 'tools/run_xrst.sh' ]
then
    echo 'tools/run_xrst.sh must be run from its parent directory.'
    exit 1
fi
if [ $# == 1 ]
then
    if [ "$1" == --help ]
    then
cat << EOF
tools/run_xrst.sh flags
possible flags
--help                     print the run_xrst.sh help message
--target_tex               create tex (instead of html) files
--exclude_dev              exclude developer documentation (group dev)
--suppress_spell_warnings  do not check for documentation spelling errors
--rst_line_numbers         sphinx errors and warnings use rst line numbers
--replace_spell_commands   replace xrst_spell commands assuming no errors
--external_links           check documentation external links
EOF
        exit 0
    fi
fi
#
# exclude_dev, extra_flags
target_tex='no'
exclude_dev='no'
extra_flags=''
while [ $# != 0 ]
do
    case "$1" in

        --target_tex)
        target_tex='yes'
        ;;

        --exclude_dev)
        exclude_dev='yes'
        ;;

        --suppress_spell_warnings)
        extra_flags+=" $1"
        ;;

        --external_links)
        extra_flags+=" $1 --skip_redirect --link_timeout 10"
        ;;

        *)
        echo "tools/run_xrst.sh: command line argument "$1" is not valid"
        exit 1
        ;;

    esac
    #
    shift
done
#
# extra_flags
if [ "$target_tex" == 'yes' ]
then
    extra_flags+=' --target tex'
else
    extra_flags+=' --target html'
fi
#
# build/html
if [ -e build/html ]
then
    rm -r build/html
fi
#
# group_list
group_list=$(tools/group_list.sh | $sed -e 's|^| |' -e 's|$| |' )
if [ "$exclude_dev" == 'yes' ]
then
    group_list=$( echo "$group_list" | $sed -e 's| dev | |' )
fi
group_list=$( echo $group_list | $sed -e 's|^ *||' -e s'| *$||' )
#
# n_job
if which nproc >& /dev/null
then
    n_job=$(nproc)
else
    n_job=$(sysctl -n hw.ncpu)
fi
#
# xrst
# python3 -m will search the current working directory first
echo_eval python3 -m xrst \
    --local_toc \
    --html_theme sphinx_rtd_theme \
    --index_page_name $index_page_name \
    --group_list $group_list \
    --number_jobs $n_job \
    $extra_flags
# -----------------------------------------------------------------------------
echo "$script_path: OK"
exit 0
