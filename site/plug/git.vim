vim9script

import autoload 'util/str.vim' as mStr
import autoload 'util/path.vim' as mPath
import autoload 'util/msg.vim' as mMsg
import autoload 'project/root.vim' as mRoot
import autoload 'tool/python.vim' as mPy

g:signify_sign_add = '|'

# keymap {{{ #
def ToggleLineHighlight(): void
    var en = get(g:, 'signify_line_highlight', 0)
    g:signify_line_highlight = !en
enddef
nnoremap <space>gl <scriptcmd>ToggleLineHighlight()<cr>

def ToggleLineNumberHighlight(): void
    var en = get(g:, 'signify_number_highlight', 0)
    g:signify_number_highlight = !en
enddef
nnoremap <space>gn <scriptcmd>ToggleLineNumberHighlight()<cr>

nnoremap <space>gd <cmd>SignifyHunkDiff<cr>


def IsGitRepo(a_dir: string = null_string): bool
    var dir = a_dir == null ? expand('%') : a_dir
    if mPath.IsFile(dir)
        dir = fnamemodify(dir, ':h')
    endif
    var res = mPy.System('git rev-parse --is-inside-work-tree', dir)
    res = res->split("\n")[0]->mStr.Strip()
    return res == 'true'
enddef


def GetCommit(a_dir: string = null_string, reflog: bool = false): list<string>
    var dir: string = a_dir == null ? mRoot.Root() : a_dir
    if !IsGitRepo(dir)
        return []
    endif

    var cmd = reflog ? 'git reflog' : 'git log --oneline'
    var res = mPy.System(cmd, dir)
    return res->split("\n")
enddef


def GetBranch(a_dir: string = null_string): list<string>
    var dir = a_dir == null ? mRoot.Root() : a_dir
    if !IsGitRepo()
        return []
    endif

    var cmd = 'git branch'
    var res = mPy.System(cmd, dir)
    return res->split("\n")->map('v:val[2 :]')
enddef


def Prepare(): number
    # record info for restoring to default

    # NOTE: signify initialize the global variables after a actual file
    # loaded, not the plugin loaded, so only can see these variables after
    # file laoded
    if !exists('g:signify_vcs_cmds')
        return 1
    endif
    if exists('g:vcSignifyBackup')
        return 0
    endif
    g:vcSignifyBackup = {}
    g:vcSignifyBackup.git = g:signify_vcs_cmds.git
    g:vcSignifyBackup.diffmodeGit = g:signify_vcs_cmds_diffmode.git
    return 0
enddef


def DoChangeBranch(line: string): void
    var branch = mStr.Strip(line)
    g:signify_vcs_cmds.git = $"git diff {branch} --no-color --no-ext-diff -U0 -- %f"
    g:signify_vcs_cmds_diffmode.git = $"git show {branch}:./%f"
    mMsg.Info($"Change branch to [{line}]")
enddef


def ChangeBranch(): void
    if Prepare()
        mMsg.Error('Failed to prepare')
        return
    endif
    fzf#run(fzf#wrap({
        source: GetBranch(),
        sink: DoChangeBranch,
    }))
enddef
nnoremap <space>gcb <scriptcmd>ChangeBranch()<cr>


def DoChangeCommit(line: string): void
    var commit = mStr.Strip(line)->split(' ')[0]
    g:signify_vcs_cmds.git = $"git diff {commit} --no-color --no-ext-diff -U0 -- %f"
    g:signify_vcs_cmds_diffmode.git = $"git show {commit}:./%f"
    mMsg.Info($"Change branch to [{line}]")
enddef


def ChangeCommit(): void
    if Prepare()
        mMsg.Error('Failed to prepare')
        return
    endif
    fzf#run(fzf#wrap({
        source: GetCommit(),
        sink: DoChangeCommit,
    }))
enddef
nnoremap <space>gcc <scriptcmd>ChangeCommit()<cr>
# }}} keymap #
