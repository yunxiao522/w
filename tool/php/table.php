<?php
class table
{
    /**表格存储id */
    private int $id;
    private array $data;
    public string $description;
    public array $meta {
        set(array $meta) {
            array_merge($this->meta, $meta);
            if (is_callable($this->auto)) {
                $this->auto($this->id, $this->data, $this->meta);
            }
        }
    }
    public Closure $auto;
    public function __construct(int $id, string $description, callable $fun = null)
    {
        $this->id = $id;
        $this->description = $description;
        if (is_callable($fun)) {
            $this->auto($fun);
        }
    }
    public function save(int $tid, int $id, array $data, array $meta = [])
    {
        $temp_meta = [];
        array_merge($temp_meta, $meta, ['pid' => $tid]);
        // 如果当前节点正是目标父级 $tid，直接存入子节点 $id（终止递归）
        if ($this->id === $tid) {
            if (!isset($this->data[$id])) {
                $this->data[$id] = new static($id, '', $this->auto);
            }
            $this->meta = $temp_meta;
            $this->data[$id]->data = $data;
            return $this;
        }

        // 如果当前节点不是 $tid，则查找或创建 $tid 节点，并向下传递
        if (!isset($this->data[$tid])) {
            $this->data[$tid] = new static($tid, '', $this->auto);
        }
        $this->data[$tid]->save($tid, $id, $data, $temp_meta);

        // 3. 返回 $this，确保链式赋值有效
        return $this;
    }
    public function auto(callable $fun)
    {
        $this->auto = $fun;
    }
}
