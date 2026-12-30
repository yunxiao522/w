<?php
require_once 'auto.php';
require_once 'folder.php';
require_once 'file.php';
require_once 'branch.php';
require_once 'tool.php';
require_once 'frame.php';
require_once 'thread.php';
require_once 'workbench.php';
require_once 'response.php';

class w
{
    private $fd;
    /**工作目录*/
    private string $work_folder = '../../';
    /**排除不在监听范围内的目录*/
    private array $exclude_folder = ['../../.git', '../../tool', '../../.github'];
    /**工作区 */
    private workbench $workbench;
    private array $work_space = [];
    /**分支集 */
    private array $branch = [];
    /**框架 */
    private frame $frame;
    /**线程 */
    public thread $thread;
    /**自动化 */
    public auto $auto;
    /**此运行应用数据 */
    public array $app = [];
    /**此运行分布式编号为0 */
    public readonly int $current_distributed_serial;
    public function __construct()
    {
        echo 'w语言工程开始' . PHP_EOL;
        $this->current_distributed_serial = 0;
        $this->init();
    }
    /**初始化函数 */
    private function init()
    {
        /**初始自动化 */
        new auto();
        /**初始化框架 */
        $this->frame = new frame($this);
        /**处理工作台 */
        $this->workbench = new workbench();
        /**初始化线程 */
        $this->thread = new thread();
        //执行自动化初始化
        $this->auto->init(function () {}, function () {});
        /**开始监听 */
        $this->watch();
    }
    /**监听函数 */
    private function watch()
    {
        $this->test();
        $this->watchFile();
        /**执行自动化-检查分支是否存在 */
        $this->auto;
    }
    /**监听文件 */
    private function watchFile(): void
    {
        $this->fd = inotify_init();
        $iterator = new RecursiveIteratorIterator(
            new RecursiveDirectoryIterator($this->work_folder, FilesystemIterator::SKIP_DOTS),
            RecursiveIteratorIterator::SELF_FIRST
        );
        echo '开始监听文件' . PHP_EOL;
        (new folder($this->work_folder, $this->fd))->addWatch();
        foreach ($iterator as $fileInfo) {
            if ($fileInfo->isDir()) {
                $folderName = $fileInfo->getPathname();
                if (!in_array(preg_replace('#^((?:\.\.?/)*[^/]+).*$#', '$1', str_replace('\\', '/', $folderName)), $this->exclude_folder)) {
                    $folder_inotify_id = (new folder($folderName, $this->fd))->addWatch();
                    /**添加文件夹监听 */
                    $this->work_space[$folder_inotify_id] = $folderName;
                }
            }
        }
        /**启动工作台 */
        $this->workbench->start($this, $this->thread, $this->frame);
        /**执行文件监听 */
        while (true) {
            $events = inotify_read($this->fd);
            if ($events) {
                foreach ($events as $event) {
                    $this->auto->inject($event['wd'], $this->work_space[$event['wd']], $event['name']);
                }
            }
        }
    }

    /**
     * 获取工作环境
     */
    public function getWorkSpace(): array
    {
        return $this->work_space;
    }

    private function test()
    {
        $this->thread->create(1, function () {}, []);
    }
}

new w();
