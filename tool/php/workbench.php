<?php
require_once 'thread.php';
require_once 'frame.php';
require_once 'w.php';
require_once 'distributed.php';

class workbench
{
    /**
     * 工作台使用的数据
     */
    private array $data;
    /**分布式类 */
    private distributed $distributed;
    /**线程表 */
    private array $thread;
    public function __construct() {}
    public function data() {}
    public function complute() {}
    public function run() {}
    public function start(w $w, thread $thread, frame $frame): self
    {
        echo '启动工作台' . PHP_EOL;
        /**获取工作使用的目录环境信息 */
        $this->thread = $w->getWorkSpace();
        /**初始化执行 */
        $this->initExce($w->app, $frame);
        /**开始执行 */
        $this->exec($frame);
        return $this;
    }
    private function initExce(array $data, frame $frame)
    {
        echo '初始化工作台数据' . PHP_EOL;
        /**赋值运行数据 */
        $this->data = $data;
        /**设置运行环境 */
        $this->setEnv($this->thread);
        /**启动运行,此运行为直接启动以运行来进行直接运行一个直接的运行方式,这个运行方式为直接以进行直接进行以进行的直接运行,此为这个运行的运行方式 */
        /**进行直接以进行的直接以运行来进行直接以计算运行数据来运行此直接以进行的直接以数据来进行的直接运行数据进行 */
        /**运行计算运行直接,以进行直接以运行数据,以计算运行直接以运行来进行此直接的数据被以进行直接数据以直接进行数据进行运行 */
        /**计算运行数据已在以进行进行在以进行数据运行 */
        /**进行计算运行运行数据运行,此为初始执行 */


        /**加载数据,此时数据为空,但是基础数据为直接以进行直接运行,这个就是数据,检查一个占位的 */
        /**运行数据计算运行,数据以在被进行直接被以进行直接数据以在被进行直接数据运行,自动化+运行 */

        /**启动运行,加载分布式执行数据运行以线程为直接进行直接以文件夹为直接,以此为一个运行来进行以进行来进行直接进行,此为一个数据 */
        echo '添加分布式节点' . PHP_EOL;
        $i = 0;
        foreach ($this->data['env'] as $k => $v) {
            $level = count(explode('/', $v['status']));
            /**获取目录文件夹下的文本 */
            $frame->disperse->setNode($k, $i++, [
                'tid' => $k,
                'runtime' => array_diff(scandir($v['position']), ['.', '..'])
            ], [
                'pid' => $k,
                'tid' => $level
            ], function (distributed $distributed) use ($k, $v, $level) {
                /**按照节点生成数据集 */
                $distributed->addGatherData($level, ['status' => $v['status'], 'meta' => ['progress' => $k, 'folder' => $v['status']]]);
            });
        }
    }
    public function exec(frame $frame)
    {
        echo '工作台运行ing...' . PHP_EOL;
        echo '启动框架运行' . PHP_EOL;
        /**框架开始执行 */
        $frame->run();
        /**启动线程 */
    }

    /**
     * 设置运行环境
     */
    public function setEnv(array $data)
    {
        $env = [];
        foreach ($data as $k => $v) {
            $env[$k] = [
                'position' => $v,
                'status' => preg_replace('/^(\.\.\/)+/', '', $v)
            ];
        }
        $this->data['env'] = $env;
    }
}
